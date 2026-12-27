#include "PEImageInfo.h"
#include <cstring>
#include <limits>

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
}

bool InspectImage(const void* data, std::size_t size, ImageInfo& out) noexcept {
    out = {};
    if (!data || size < 64) return false;
    const auto* p = static_cast<const std::uint8_t*>(data);
    if (p[0] != 'M' || p[1] != 'Z') return false;

    std::uint32_t pe = 0;
    if (!Read32(p, size, 0x3c, pe)) return false;
    if (pe > size || size - pe < 24 || p[pe] != 'P' || p[pe + 1] != 'E' ||
        p[pe + 2] != 0 || p[pe + 3] != 0) return false;

    std::uint16_t machine = 0, sections = 0, optionalSize = 0, magic = 0;
    if (!Read16(p, size, static_cast<std::size_t>(pe) + 4, machine) ||
        !Read16(p, size, static_cast<std::size_t>(pe) + 6, sections) ||
        !Read16(p, size, static_cast<std::size_t>(pe) + 20, optionalSize)) return false;

    const std::size_t optional = static_cast<std::size_t>(pe) + 24;
    if (optionalSize < 64 || optional > size || size - optional < optionalSize ||
        !Read16(p, size, optional, magic)) return false;

    if (magic == 0x010b) out.format = Format::PE32;
    else if (magic == 0x020b) out.format = Format::PE32Plus;
    else return false;

    std::uint32_t imageSize = 0, headersSize = 0;
    if (!Read32(p, size, optional + 56, imageSize) ||
        !Read32(p, size, optional + 60, headersSize)) return false;

    const std::size_t table = optional + optionalSize;
    if (table > size || static_cast<std::size_t>(sections) > (size - table) / 40) return false;

    // Validate every section's raw-data range before accepting the image.
    for (std::uint16_t i = 0; i < sections; ++i) {
        const std::size_t entry = table + static_cast<std::size_t>(i) * 40;
        std::uint32_t rawSize = 0, rawOffset = 0;
        if (!Read32(p, size, entry + 16, rawSize) ||
            !Read32(p, size, entry + 20, rawOffset)) return false;
        if (rawSize != 0 && (rawOffset > size || rawSize > size - rawOffset)) return false;
    }

    out.machine = static_cast<Machine>(machine);
    out.optional_header_size = optionalSize;
    out.section_count = sections;
    out.section_table_offset = static_cast<std::uint32_t>(table);
    out.size_of_image = imageSize;
    out.size_of_headers = headersSize;
    out.valid = true;
    return true;
}

bool GetSectionInfo(const void* data, std::size_t size, const ImageInfo& image,
                    std::uint16_t index, SectionInfo& out) noexcept {
    out = {};
    if (!data || !image.valid || index >= image.section_count) return false;
    const auto* p = static_cast<const std::uint8_t*>(data);
    const std::size_t entry = static_cast<std::size_t>(image.section_table_offset) +
                              static_cast<std::size_t>(index) * 40;
    if (entry > size || size - entry < 40) return false;
    std::memcpy(out.name, p + entry, 8);
    out.name[8] = '\0';
    return Read32(p, size, entry + 8, out.virtual_size) &&
           Read32(p, size, entry + 12, out.virtual_address) &&
           Read32(p, size, entry + 16, out.raw_size) &&
           Read32(p, size, entry + 20, out.raw_offset) &&
           Read32(p, size, entry + 36, out.characteristics);
}

bool RvaToFileOffset(const void* data, std::size_t size, const ImageInfo& image,
                     std::uint32_t rva, std::uint32_t& fileOffset) noexcept {
    fileOffset = 0;
    if (!data || !image.valid) return false;

    if (rva < image.size_of_headers && rva < size) {
        fileOffset = rva;
        return true;
    }

    for (std::uint16_t i = 0; i < image.section_count; ++i) {
        SectionInfo section{};
        if (!GetSectionInfo(data, size, image, i, section)) return false;
        const std::uint32_t span = section.virtual_size > section.raw_size
            ? section.virtual_size : section.raw_size;
        if (rva < section.virtual_address) continue;
        const std::uint32_t delta = rva - section.virtual_address;
        if (delta >= span || delta >= section.raw_size) continue;
        if (section.raw_offset > size || delta > size - section.raw_offset) return false;
        const std::uint32_t offset = section.raw_offset + delta;
        if (offset >= size) return false;
        fileOffset = offset;
        return true;
    }
    return false;
}
}
