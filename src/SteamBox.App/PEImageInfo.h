#pragma once
#include <cstddef>
#include <cstdint>

namespace steambox::pe {
enum class Format : std::uint8_t { Unknown, PE32, PE32Plus };
enum class Machine : std::uint16_t { Unknown=0, X86=0x014c, X64=0x8664, ARM=0x01c0, ARMNT=0x01c4, ARM64=0xaa64 };

struct ImageInfo {
    Format format{Format::Unknown};
    Machine machine{Machine::Unknown};
    std::uint16_t optional_header_size{0};
    std::uint16_t section_count{0};
    std::uint32_t section_table_offset{0};
    std::uint32_t size_of_image{0};
    std::uint32_t size_of_headers{0};
    std::uint64_t preferred_image_base{0};
    std::uint32_t base_relocation_rva{0};
    std::uint32_t base_relocation_size{0};
    bool valid{false};
};

struct SectionInfo {
    char name[9]{};
    std::uint32_t virtual_size{0};
    std::uint32_t virtual_address{0};
    std::uint32_t raw_size{0};
    std::uint32_t raw_offset{0};
    std::uint32_t characteristics{0};
};

// Parses and validates PE headers only; it never loads or executes the image.
bool InspectImage(const void* bytes, std::size_t size, ImageInfo& output) noexcept;
bool GetSectionInfo(const void* bytes, std::size_t size, const ImageInfo& image,
                    std::uint16_t index, SectionInfo& output) noexcept;
// Converts an RVA backed by file data to a file offset. Zero-fill-only RVAs fail.
bool RvaToFileOffset(const void* bytes, std::size_t size, const ImageInfo& image,
                     std::uint32_t rva, std::uint32_t& fileOffset) noexcept;
}
