#include "PEImageLayout.h"
#include <cstring>
#include <limits>

namespace steambox::pe {
bool BuildImageLayout(const void* fileBytes, std::size_t fileSize,
                      const ImageInfo& image, void* destination,
                      std::size_t destinationSize) noexcept {
    if (!fileBytes || !destination || !image.valid ||
        image.size_of_image == 0 || destinationSize < image.size_of_image ||
        image.size_of_headers == 0 || image.size_of_headers > fileSize ||
        image.size_of_headers > image.size_of_image) return false;

    auto* output = static_cast<std::uint8_t*>(destination);
    const auto* input = static_cast<const std::uint8_t*>(fileBytes);

    // Validate all virtual ranges and reject overlaps before modifying destination.
    for (std::uint16_t i = 0; i < image.section_count; ++i) {
        SectionInfo a{};
        if (!GetSectionInfo(fileBytes, fileSize, image, i, a)) return false;
        const std::uint32_t spanA = a.virtual_size > a.raw_size ? a.virtual_size : a.raw_size;
        if (spanA == 0) continue;
        if (a.virtual_address < image.size_of_headers ||
            a.virtual_address > image.size_of_image ||
            spanA > image.size_of_image - a.virtual_address) return false;
        if (a.raw_size != 0 &&
            (a.raw_offset > fileSize || a.raw_size > fileSize - a.raw_offset)) return false;

        const std::uint64_t aStart = a.virtual_address;
        const std::uint64_t aEnd = aStart + spanA;
        for (std::uint16_t j = 0; j < i; ++j) {
            SectionInfo b{};
            if (!GetSectionInfo(fileBytes, fileSize, image, j, b)) return false;
            const std::uint32_t spanB = b.virtual_size > b.raw_size ? b.virtual_size : b.raw_size;
            if (spanB == 0) continue;
            const std::uint64_t bStart = b.virtual_address;
            const std::uint64_t bEnd = bStart + spanB;
            if (aStart < bEnd && bStart < aEnd) return false;
        }
    }

    std::memset(output, 0, image.size_of_image);
    std::memcpy(output, input, image.size_of_headers);
    for (std::uint16_t i = 0; i < image.section_count; ++i) {
        SectionInfo section{};
        if (!GetSectionInfo(fileBytes, fileSize, image, i, section)) return false;
        if (section.raw_size != 0)
            std::memcpy(output + section.virtual_address,
                        input + section.raw_offset, section.raw_size);
    }
    return true;
}
}
