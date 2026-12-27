#include "PERelocations.h"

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
void Write32(std::uint8_t* p, std::size_t o, std::uint32_t v) noexcept {
    p[o] = static_cast<std::uint8_t>(v);
    p[o + 1] = static_cast<std::uint8_t>(v >> 8);
    p[o + 2] = static_cast<std::uint8_t>(v >> 16);
    p[o + 3] = static_cast<std::uint8_t>(v >> 24);
}
void Write64(std::uint8_t* p, std::size_t o, std::uint64_t v) noexcept {
    Write32(p, o, static_cast<std::uint32_t>(v));
    Write32(p, o + 4, static_cast<std::uint32_t>(v >> 32));
}
bool ValidateBlocks(const std::uint8_t* p, std::size_t size, const ImageInfo& image,
                    std::uint32_t& count) noexcept {
    count = 0;
    if (image.base_relocation_rva == 0 || image.base_relocation_size == 0) return true;
    const std::uint64_t end = static_cast<std::uint64_t>(image.base_relocation_rva) +
                              image.base_relocation_size;
    if (end > image.size_of_image || end > size) return false;
    std::size_t cursor = image.base_relocation_rva;
    const std::size_t directoryEnd = static_cast<std::size_t>(end);
    while (cursor < directoryEnd) {
        if (directoryEnd - cursor < 8) return false;
        std::uint32_t pageRva = 0, blockSize = 0;
        if (!Read32(p, size, cursor, pageRva) ||
            !Read32(p, size, cursor + 4, blockSize)) return false;
        if (blockSize < 8 || (blockSize & 1u) != 0 || blockSize > directoryEnd - cursor)
            return false;
        const std::uint32_t entries = (blockSize - 8) / 2;
        for (std::uint32_t i = 0; i < entries; ++i) {
            std::uint16_t item = 0;
            if (!Read16(p, size, cursor + 8 + static_cast<std::size_t>(i) * 2, item)) return false;
            const std::uint16_t type = item >> 12;
            const std::uint32_t offset = item & 0x0fffu;
            if (type == 0) continue;
            const bool supported = image.format == Format::PE32
                ? type == 3 : type == 10;
            if (!supported) return false;
            const std::uint64_t target = static_cast<std::uint64_t>(pageRva) + offset;
            const std::size_t width = image.format == Format::PE32 ? 4 : 8;
            if (target > image.size_of_image || width > image.size_of_image - target ||
                target > size || width > size - static_cast<std::size_t>(target)) return false;
            const std::uint64_t relocationStart = image.base_relocation_rva;
            const std::uint64_t relocationEnd = relocationStart + image.base_relocation_size;
            if (target < relocationEnd && relocationStart < target + width) return false;
            if (count != UINT32_MAX) ++count;
        }
        cursor += blockSize;
    }
    return cursor == directoryEnd;
}
}

bool ApplyBaseRelocations(void* mappedImage, std::size_t mappedSize,
                          const ImageInfo& image, std::uint64_t actualImageBase,
                          std::uint32_t* appliedCount) noexcept {
    if (appliedCount) *appliedCount = 0;
    if (!mappedImage || !image.valid || image.size_of_image == 0 ||
        mappedSize < image.size_of_image) return false;
    if (image.format == Format::PE32 && actualImageBase > 0xffffffffull) return false;
    if (actualImageBase == image.preferred_image_base) return true;
    if (image.base_relocation_rva == 0 || image.base_relocation_size == 0) return false;

    auto* p = static_cast<std::uint8_t*>(mappedImage);
    std::uint32_t count = 0;
    if (!ValidateBlocks(p, mappedSize, image, count)) return false;

    const std::uint32_t delta32 = static_cast<std::uint32_t>(actualImageBase) -
                                  static_cast<std::uint32_t>(image.preferred_image_base);
    const std::uint64_t delta64 = actualImageBase - image.preferred_image_base;
    std::size_t cursor = image.base_relocation_rva;
    const std::size_t directoryEnd = static_cast<std::size_t>(image.base_relocation_rva) +
                                     image.base_relocation_size;
    while (cursor < directoryEnd) {
        std::uint32_t pageRva = 0, blockSize = 0;
        if (!Read32(p, mappedSize, cursor, pageRva) ||
            !Read32(p, mappedSize, cursor + 4, blockSize)) return false;
        const std::uint32_t entries = (blockSize - 8) / 2;
        for (std::uint32_t i = 0; i < entries; ++i) {
            std::uint16_t item = 0;
            if (!Read16(p, mappedSize, cursor + 8 + static_cast<std::size_t>(i) * 2, item)) return false;
            const std::uint16_t type = item >> 12;
            if (type == 0) continue;
            const std::size_t target = static_cast<std::size_t>(pageRva) + (item & 0x0fffu);
            if (image.format == Format::PE32) {
                std::uint32_t value = 0;
                if (!Read32(p, mappedSize, target, value)) return false;
                Write32(p, target, value + delta32);
            } else {
                std::uint64_t value = 0;
                if (!Read64(p, mappedSize, target, value)) return false;
                Write64(p, target, value + delta64);
            }
        }
        cursor += blockSize;
    }
    if (appliedCount) *appliedCount = count;
    return true;
}
}
