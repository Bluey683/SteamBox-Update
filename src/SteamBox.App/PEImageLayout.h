#pragma once
#include "PEImageInfo.h"
#include <cstddef>
#include <cstdint>

namespace steambox::pe {
// Copies PE headers and section bytes into caller-owned, non-executable memory.
// The destination is treated as a data buffer; no protections or code execution occur.
bool BuildImageLayout(const void* fileBytes, std::size_t fileSize,
                      const ImageInfo& image, void* destination,
                      std::size_t destinationSize) noexcept;
}
