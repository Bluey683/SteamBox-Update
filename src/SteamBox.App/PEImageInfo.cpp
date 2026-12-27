#include "PEImageInfo.h"
namespace steambox::pe {
namespace {
bool Read16(const std::uint8_t* p,std::size_t n,std::size_t o,std::uint16_t& v) noexcept { if(o>n||n-o<2)return false; v=static_cast<std::uint16_t>(p[o])|static_cast<std::uint16_t>(p[o+1]<<8); return true; }
bool Read32(const std::uint8_t* p,std::size_t n,std::size_t o,std::uint32_t& v) noexcept { if(o>n||n-o<4)return false; v=static_cast<std::uint32_t>(p[o])|(static_cast<std::uint32_t>(p[o+1])<<8)|(static_cast<std::uint32_t>(p[o+2])<<16)|(static_cast<std::uint32_t>(p[o+3])<<24); return true; }
}
bool InspectImage(const void* data,std::size_t size,ImageInfo& out) noexcept {
out={}; if(!data||size<64)return false; auto p=static_cast<const std::uint8_t*>(data); if(p[0]!='M'||p[1]!='Z')return false;
std::uint32_t pe=0; if(!Read32(p,size,0x3c,pe))return false;
if(pe>size||size-pe<24||p[pe]!='P'||p[pe+1]!='E'||p[pe+2]!=0||p[pe+3]!=0)return false;
std::uint16_t machine=0, optionalSize=0, magic=0;
if(!Read16(p,size,static_cast<std::size_t>(pe)+4,machine)||!Read16(p,size,static_cast<std::size_t>(pe)+20,optionalSize))return false;
const std::size_t optional=static_cast<std::size_t>(pe)+24;
if(optionalSize<2||optional>size||size-optional<optionalSize||!Read16(p,size,optional,magic))return false;
if(magic==0x010b)out.format=Format::PE32; else if(magic==0x020b)out.format=Format::PE32Plus; else return false;
out.machine=static_cast<Machine>(machine); out.optional_header_size=optionalSize; out.valid=true; return true;
}
}
