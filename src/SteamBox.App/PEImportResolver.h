#pragma once
#include "PEImageInfo.h"
#include <cstddef>
#include <cstdint>

namespace steambox::pe {
// Runtime callback must resolve only explicitly supported APIs to guest-callable
// thunk addresses. Return false for unavailable modules/functions.
using ImportResolver = bool (*)(void* context, const char* moduleName,
                                const char* functionName, bool byOrdinal,
                                std::uint16_t ordinal, std::uint64_t& address) noexcept;

// Resolves imports from the original file and patches the IAT in a laid-out image.
// All patches are staged first; on failure the mapped image remains unchanged.
bool ResolveImports(const void* fileBytes, std::size_t fileSize,
                    const ImageInfo& image, void* mappedImage,
                    std::size_t mappedSize, ImportResolver resolver,
                    void* context, std::uint32_t* resolvedCount = nullptr) noexcept;
}
