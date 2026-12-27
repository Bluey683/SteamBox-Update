#pragma once
#include <cstddef>
#include <cstdint>
namespace steambox::pe {
enum class Format : std::uint8_t { Unknown, PE32, PE32Plus };
enum class Machine : std::uint16_t { Unknown=0, X86=0x014c, X64=0x8664, ARM=0x01c0, ARMNT=0x01c4, ARM64=0xaa64 };
struct ImageInfo { Format format{Format::Unknown}; Machine machine{Machine::Unknown}; std::uint16_t optional_header_size{0}; bool valid{false}; };
// Parses PE headers only; does not load or execute the image.
bool InspectImage(const void* bytes, std::size_t size, ImageInfo& output) noexcept;
}
