#include "PEImportResolver.h"
#include "PEImports.h"
#include <vector>

namespace steambox::pe {
namespace {
bool Read16(const std::uint8_t* p, std::size_t n, std::size_t o, std::uint16_t& v) noexcept {
    if (o > n || n - o < 2) return false;
    v = static_cast<std::uint16_t>(p[o]) |
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(p[o + 1]) << 8);
    return true;
}
bool Read32(const std::uint8_t* p, std::size_t n, std::size_t o, std::uint32_t& v) noexcept {
    if (o > n || n - o < 4) return false;
    v = static_cast<std::uint32_t>(p[o]) |
        (static_cast<std::uint32_t>(p[o + 1]) << 8) |
        (static_cast<std::uint32_t>(p[o + 2]) << 16) |
        (static_cast<std::uint32_t>(p[o + 3]) << 24);
    return true;
}
bool Read64(const std::uint8_t* p, std::size_t n, std::size_t o, std::uint64_t& v) noexcept {
    std::uint32_t lo=0, hi=0;
    if (!Read32(p,n,o,lo) || !Read32(p,n,o+4,hi)) return false;
    v=static_cast<std::uint64_t>(lo)|(static_cast<std::uint64_t>(hi)<<32);
    return true;
}
void Write32(std::uint8_t* p,std::size_t o,std::uint32_t v) noexcept {
    p[o]=static_cast<std::uint8_t>(v); p[o+1]=static_cast<std::uint8_t>(v>>8);
    p[o+2]=static_cast<std::uint8_t>(v>>16); p[o+3]=static_cast<std::uint8_t>(v>>24);
}
void Write64(std::uint8_t* p,std::size_t o,std::uint64_t v) noexcept {
    Write32(p,o,static_cast<std::uint32_t>(v)); Write32(p,o+4,static_cast<std::uint32_t>(v>>32));
}
bool ReadString(const std::uint8_t* p,std::size_t n,std::size_t off,char* out,std::size_t cap) noexcept {
    if (!out || cap<2 || off>=n) return false;
    std::size_t i=0;
    while (i+1<cap && off+i<n && p[off+i]!=0) { out[i]=static_cast<char>(p[off+i]); ++i; }
    if (off+i>=n || p[off+i]!=0) { out[0]=0; return false; }
    out[i]=0; return i!=0;
}
struct Patch { std::uint32_t offset; std::uint64_t value; bool is64; };
}

bool ResolveImports(const void* fileBytes,std::size_t fileSize,const ImageInfo& image,
                    void* mappedImage,std::size_t mappedSize,ImportResolver resolver,
                    void* context,std::uint32_t* resolvedCount) noexcept {
    if (resolvedCount) *resolvedCount=0;
    if (!fileBytes || !mappedImage || !image.valid || !resolver ||
        mappedSize<image.size_of_image) return false;
    try {
        ImportDirectoryInfo directory{};
        if (!GetImportDirectory(fileBytes,fileSize,image,directory)) return false;
        if (!directory.present) return true;
        std::uint32_t directoryOffset=0;
        if (!RvaToFileOffset(fileBytes,fileSize,image,directory.virtual_address,directoryOffset)) return false;
        const auto* file=static_cast<const std::uint8_t*>(fileBytes);
        auto* mapped=static_cast<std::uint8_t*>(mappedImage);
        const bool is64=image.format==Format::PE32Plus;
        const std::size_t width=is64?8:4;
        const std::uint64_t ordinalFlag=is64?0x8000000000000000ull:0x80000000ull;
        std::vector<Patch> patches;
        bool terminated=false;
        for (std::uint32_t mi=0; mi<directory.descriptor_count; ++mi) {
            const std::size_t desc=static_cast<std::size_t>(directoryOffset)+static_cast<std::size_t>(mi)*20;
            std::uint32_t original=0,timestamp=0,forwarder=0,nameRva=0,firstThunk=0;
            if (!Read32(file,fileSize,desc,original) || !Read32(file,fileSize,desc+4,timestamp) ||
                !Read32(file,fileSize,desc+8,forwarder) || !Read32(file,fileSize,desc+12,nameRva) ||
                !Read32(file,fileSize,desc+16,firstThunk)) return false;
            if (!(original|timestamp|forwarder|nameRva|firstThunk)) { terminated=true; break; }
            if (!nameRva || !firstThunk) return false;
            std::uint32_t nameOffset=0;
            char module[260]{};
            if (!RvaToFileOffset(fileBytes,fileSize,image,nameRva,nameOffset) ||
                !ReadString(file,fileSize,nameOffset,module,sizeof(module))) return false;
            const std::uint32_t lookupRva=original?original:firstThunk;
            bool thunkTerminated=false;
            for (std::uint32_t si=0; si<65536; ++si) {
                const std::uint64_t lookupWide=static_cast<std::uint64_t>(lookupRva)+static_cast<std::uint64_t>(si)*width;
                const std::uint64_t iatWide=static_cast<std::uint64_t>(firstThunk)+static_cast<std::uint64_t>(si)*width;
                if (lookupWide>0xffffffffull || iatWide>0xffffffffull) return false;
                std::uint32_t lookupOffset=0;
                if (!RvaToFileOffset(fileBytes,fileSize,image,static_cast<std::uint32_t>(lookupWide),lookupOffset)) return false;
                std::uint64_t thunk=0;
                if (is64) { if (!Read64(file,fileSize,lookupOffset,thunk)) return false; }
                else { std::uint32_t v=0; if (!Read32(file,fileSize,lookupOffset,v)) return false; thunk=v; }
                if (!thunk) { thunkTerminated=true; break; }
                char function[260]{};
                bool byOrdinal=(thunk&ordinalFlag)!=0;
                std::uint16_t ordinal=0;
                if (byOrdinal) ordinal=static_cast<std::uint16_t>(thunk&0xffffu);
                else {
                    if (thunk>0xffffffffull) return false;
                    std::uint32_t hintNameOffset=0;
                    if (!RvaToFileOffset(fileBytes,fileSize,image,static_cast<std::uint32_t>(thunk),hintNameOffset)) return false;
                    std::uint16_t hint=0;
                    if (!Read16(file,fileSize,hintNameOffset,hint) ||
                        !ReadString(file,fileSize,static_cast<std::size_t>(hintNameOffset)+2,function,sizeof(function))) return false;
                }
                std::uint64_t address=0;
                if (!resolver(context,module,function,byOrdinal,ordinal,address) || address==0) return false;
                if (!is64 && address>0xffffffffull) return false;
                if (iatWide>mappedSize || width>mappedSize-static_cast<std::size_t>(iatWide)) return false;
                patches.push_back({static_cast<std::uint32_t>(iatWide),address,is64});
            }
            if (!thunkTerminated) return false;
        }
        if (!terminated) return false;
        for (const auto& patch:patches) {
            if (patch.is64) Write64(mapped,patch.offset,patch.value);
            else Write32(mapped,patch.offset,static_cast<std::uint32_t>(patch.value));
        }
        if (resolvedCount) *resolvedCount=static_cast<std::uint32_t>(patches.size());
        return true;
    } catch (...) { return false; }
}
}
