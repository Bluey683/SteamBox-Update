#pragma once
#include "PEImportResolver.h"
#include <cstdint>
#include <string>
#include <vector>

namespace steambox::pe {
// Explicit allowlist of guest-callable compatibility shims. The registry never
// loads host DLLs or calls LoadLibrary/GetProcAddress.
class Win32ApiRegistry final {
public:
    bool RegisterFunction(const char* moduleName, const char* functionName,
                          std::uint64_t guestAddress);
    bool RegisterOrdinal(const char* moduleName, std::uint16_t ordinal,
                         std::uint64_t guestAddress);
    bool Resolve(const char* moduleName, const char* functionName,
                 bool byOrdinal, std::uint16_t ordinal,
                 std::uint64_t& guestAddress) const noexcept;
    std::size_t Size() const noexcept { return entries_.size(); }
    void Clear() noexcept { entries_.clear(); }

    static bool ResolveCallback(void* context, const char* moduleName,
                                const char* functionName, bool byOrdinal,
                                std::uint16_t ordinal,
                                std::uint64_t& guestAddress) noexcept;
private:
    struct Entry {
        std::string module;
        std::string symbol;
        std::uint16_t ordinal{0};
        std::uint64_t address{0};
        bool byOrdinal{false};
    };
    std::vector<Entry> entries_;
};
}
