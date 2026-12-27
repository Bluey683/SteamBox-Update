#include "PEImports.h"
#include <cstring>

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
    std::uint32_t lo = 0, hi = 0;
    if (!Read32(p, n, o, lo) || !Read32(p, n, o + 4, hi)) return false;
    v = static_cast<std::uint64_t>(lo) | (static_cast<std::uint64_t>(hi) << 32);
    return true;
}
bool ReadString(const std::uint8_t* p, std::size_t n, std::size_t offset,
                char* output, std::size_t capacity) noexcept {
    if (!output || capacity == 0 || offset >= n) return false;
    std::size_t i = 0;
    while (i + 1 < capacity && offset + i < n && p[offset + i] != 0) {
        output[i] = static_cast<char>(p[offset + i]);
        ++i;
    }
    if (offset + i >= n || p[offset + i] != 0) { output[0] = 0; return false; }
    output[i] = 0;
    return true;
}
bool ReadThunk(const std::uint8_t* p, std::size_t n, std::size_t offset,
               bool is64, std::uint64_t& value) noexcept {
    if (is64) return Read64(p, n, offset, value);
    std::uint32_t v = 0;
    if (!Read32(p, n, offset, v)) return false;
    value = v;
    return true;
}
}

bool GetImportDirectory(const void* data, std::size_t size, const ImageInfo& image,
                        ImportDirectoryInfo& out) noexcept {
    out = {};
    if (!data || !image.valid) return false;
    const auto* p = static_cast<const std::uint8_t*>(data);
    const std::size_t peOffset = static_cast<std::size_t>(image.section_table_offset) -
                                 image.optional_header_size - 24;
    const std::size_t optional = peOffset + 24;
    const std::size_t countOffset = optional + (image.format == Format::PE32 ? 92 : 108);
    const std::size_t directoryOffset = optional + (image.format == Format::PE32 ? 96 : 112);
    std::uint32_t directoryCount = 0;
    if (!Read32(p, size, countOffset, directoryCount)) return false;
    if (directoryCount <= 1) return true;
    std::uint32_t rva = 0, directorySize = 0;
    if (!Read32(p, size, directoryOffset + 8, rva) ||
        !Read32(p, size, directoryOffset + 12, directorySize)) return false;
    if (rva == 0 && directorySize == 0) return true;
    if (rva == 0 || directorySize < 20) return false;
    std::uint32_t fileOffset = 0;
    if (!RvaToFileOffset(data, size, image, rva, fileOffset) ||
        fileOffset > size || directorySize > size - fileOffset) return false;
    out.virtual_address = rva;
    out.size = directorySize;
    out.descriptor_count = directorySize / 20;
    out.present = true;
    return true;
}

bool GetImportModule(const void* data, std::size_t size, const ImageInfo& image,
                     std::uint32_t moduleIndex, ImportModuleInfo& out) noexcept {
    out = {};
    ImportDirectoryInfo directory{};
    if (!GetImportDirectory(data, size, image, directory)) return false;
    if (!directory.present || moduleIndex >= directory.descriptor_count) return false;
    const auto* p = static_cast<const std::uint8_t*>(data);
    std::uint32_t directoryOffset = 0;
    if (!RvaToFileOffset(data, size, image, directory.virtual_address, directoryOffset)) return false;
    const std::size_t entry = static_cast<std::size_t>(directoryOffset) +
                              static_cast<std::size_t>(moduleIndex) * 20;
    std::uint32_t original = 0, timestamp = 0, nameRva = 0, firstThunk = 0;
    if (!Read32(p, size, entry, original) || !Read32(p, size, entry + 4, timestamp) ||
        !Read32(p, size, entry + 12, nameRva) || !Read32(p, size, entry + 16, firstThunk)) return false;
    if (original == 0 && timestamp == 0 && nameRva == 0 && firstThunk == 0) return false;
    std::uint32_t nameOffset = 0;
    if (!RvaToFileOffset(data, size, image, nameRva, nameOffset) ||
        !ReadString(p, size, nameOffset, out.name, sizeof(out.name))) return false;
    out.lookup_table_rva = original ? original : firstThunk;
    out.address_table_rva = firstThunk;
    out.timestamp = timestamp;
    return true;
}

bool GetImportSymbol(const void* data, std::size_t size, const ImageInfo& image,
                     const ImportModuleInfo& module, std::uint32_t symbolIndex,
                     ImportSymbolInfo& out) noexcept {
    out = {};
    if (!data || !image.valid || module.lookup_table_rva == 0) return false;
    const bool is64 = image.format == Format::PE32Plus;
    const std::size_t width = is64 ? 8 : 4;
    const std::uint64_t ordinalFlag = is64 ? 0x8000000000000000ull : 0x80000000ull;
    const std::uint64_t mask = is64 ? 0x7fffffffffffffffull : 0x7fffffffull;
    const std::uint64_t maxValue = is64 ? UINT64_MAX : 0xffffffffull;
    if (symbolIndex > (maxValue - module.lookup_table_rva) / width) return false;
    const std::uint64_t thunkRvaWide = static_cast<std::uint64_t>(module.lookup_table_rva) +
                                       static_cast<std::uint64_t>(symbolIndex) * width;
    if (thunkRvaWide > 0xffffffffull) return false;
    const std::uint32_t thunkRva = static_cast<std::uint32_t>(thunkRvaWide);
    std::uint32_t thunkOffset = 0;
    if (!RvaToFileOffset(data, size, image, thunkRva, thunkOffset)) return false;
    const auto* p = static_cast<const std::uint8_t*>(data);
    std::uint64_t value = 0;
    if (!ReadThunk(p, size, thunkOffset, is64, value) || value == 0) return false;
    if ((value & ordinalFlag) != 0) {
        out.by_ordinal = true;
        out.ordinal = static_cast<std::uint16_t>(value & 0xffffu);
        return true;
    }
    if ((value & ~mask) != 0 || value > 0xffffffffull) return false;
    std::uint32_t nameOffset = 0;
    if (!RvaToFileOffset(data, size, image, static_cast<std::uint32_t>(value), nameOffset) ||
        !Read16(p, size, nameOffset, out.hint) ||
        !ReadString(p, size, static_cast<std::size_t>(nameOffset) + 2,
                    out.name, sizeof(out.name))) return false;
    return true;
}
}
