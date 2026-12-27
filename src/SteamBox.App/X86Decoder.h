#pragma once
#include <cstddef>
#include <cstdint>
namespace steambox::jit {
enum class X86Operation : std::uint8_t { Invalid, Nop, Return, Breakpoint, MoveImmediate, PushRegister, PopRegister, CallRelative, JumpRelative, ConditionalJump };
struct X86Instruction { X86Operation operation{X86Operation::Invalid}; std::uint8_t length{0}; std::uint8_t register_index{0}; std::uint8_t operand_bits{0}; std::uint8_t condition_code{0}; std::int64_t immediate{0}; };
// Conservative decoder for a small subset; unknown instructions are rejected.
bool DecodeX86Instruction(const std::uint8_t* code, std::size_t available, bool mode64, X86Instruction& output) noexcept;
}
