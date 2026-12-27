#pragma once
#include "PEImageInfo.h"
#include <cstddef>
#include <cstdint>

namespace steambox::pe {
// Applies supported base relocations to an already laid-out, ordinary data buffer.
// Supported: IMAGE_REL_BASED_HIGHLOW for PE32 and IMAGE_REL_BASED_DIR64 for PE32+.
// IMAGE_REL_BASED_ABSOLUTE entries are padding. No executable permissions are set.
bool ApplyBaseRelocations(void* mappedImage, std::size_t mappedSize,
                          const ImageInfo& image, std::uint64_t actualImageBase,
                          std::uint32_t* appliedCount = nullptr) noexcept;
}
