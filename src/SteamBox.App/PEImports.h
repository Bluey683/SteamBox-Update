#pragma once
#include "PEImageInfo.h"

namespace steambox::pe {
struct ImportDirectoryInfo {
    std::uint32_t virtual_address{0};
    std::uint32_t size{0};
    std::uint32_t descriptor_count{0};
    bool present{false};
};
struct ImportModuleInfo {
    char name[260]{};
    std::uint32_t lookup_table_rva{0};
    std::uint32_t address_table_rva{0};
    std::uint32_t timestamp{0};
};
struct ImportSymbolInfo {
    char name[260]{};
    std::uint16_t hint{0};
    std::uint16_t ordinal{0};
    bool by_ordinal{false};
};

// Inspects the import directory and names only. Does not load DLLs or resolve APIs.
bool GetImportDirectory(const void* fileBytes, std::size_t fileSize,
                        const ImageInfo& image, ImportDirectoryInfo& output) noexcept;
bool GetImportModule(const void* fileBytes, std::size_t fileSize,
                     const ImageInfo& image, std::uint32_t moduleIndex,
                     ImportModuleInfo& output) noexcept;
bool GetImportSymbol(const void* fileBytes, std::size_t fileSize,
                     const ImageInfo& image, const ImportModuleInfo& module,
                     std::uint32_t symbolIndex, ImportSymbolInfo& output) noexcept;
}
