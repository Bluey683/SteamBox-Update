#include "X86Decoder.h"
namespace steambox::jit {
namespace {
bool ReadSigned(const std::uint8_t* c,std::size_t n,std::size_t p,unsigned bytes,std::int64_t& v) noexcept { if(p+bytes>n)return false; v=0; for(unsigned i=0;i<bytes;++i)v|=static_cast<std::int64_t>(c[p+i])<<(i*8); const unsigned bits=bytes*8; if(bits<64&&(v&(std::int64_t{1}<<(bits-1))))v|=(~std::int64_t{0})<<bits; return true; }
}
bool DecodeX86Instruction(const std::uint8_t* c,std::size_t n,bool mode64,X86Instruction& o) noexcept {
o={}; if(!c||!n)return false; std::size_t p=0; bool op16=false; std::uint8_t rex=0;
while(p<n&&p<8){auto b=c[p]; if(b==0x66){op16=true;++p;continue;} if(mode64&&b>=0x40&&b<=0x4f){rex=b;++p;continue;} break;} if(p>=n||p>=15)return false; auto op=c[p++]; o.operand_bits=(mode64&&(rex&8))?64:(op16?16:32);
if(op==0x90)o.operation=X86Operation::Nop; else if(op==0xc3)o.operation=X86Operation::Return; else if(op==0xcc)o.operation=X86Operation::Breakpoint;
else if(op>=0xb8&&op<=0xbf){o.operation=X86Operation::MoveImmediate;o.register_index=static_cast<std::uint8_t>((op-0xb8)+((rex&1)?8:0));unsigned bytes=o.operand_bits==16?2:(o.operand_bits==64?8:4);if(!ReadSigned(c,n,p,bytes,o.immediate))return false;p+=bytes;}
else if(op>=0x50&&op<=0x57){o.operation=X86Operation::PushRegister;o.register_index=static_cast<std::uint8_t>((op-0x50)+((rex&1)?8:0));}
else if(op>=0x58&&op<=0x5f){o.operation=X86Operation::PopRegister;o.register_index=static_cast<std::uint8_t>((op-0x58)+((rex&1)?8:0));}
else if(op==0xe8||op==0xe9||op==0xeb){unsigned bytes=op==0xeb?1:4;if(!ReadSigned(c,n,p,bytes,o.immediate))return false;p+=bytes;o.operation=op==0xe8?X86Operation::CallRelative:X86Operation::JumpRelative;}
else if(op>=0x70&&op<=0x7f){if(!ReadSigned(c,n,p,1,o.immediate))return false;++p;o.operation=X86Operation::ConditionalJump;o.condition_code=static_cast<std::uint8_t>(op&15);}
else if(op==0x0f&&p<n&&c[p]>=0x80&&c[p]<=0x8f){o.condition_code=static_cast<std::uint8_t>(c[p++]&15);if(!ReadSigned(c,n,p,4,o.immediate))return false;p+=4;o.operation=X86Operation::ConditionalJump;}
else return false; if(p>15)return false;o.length=static_cast<std::uint8_t>(p);return true; }
}
