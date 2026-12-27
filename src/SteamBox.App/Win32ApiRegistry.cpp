#include "Win32ApiRegistry.h"
#include <cctype>

namespace steambox::pe {
namespace {
std::string Normalize(const char* value) {
    if (!value) return {};
    std::string result(value);
    for (char& c : result) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return result;
}
bool ValidModule(const std::string& module) noexcept {
    return !module.empty() && module.size() < 260 &&
           module.find_first_of("/\\:") == std::string::npos;
}
}

bool Win32ApiRegistry::RegisterFunction(const char* moduleName, const char* functionName,
                                        std::uint64_t guestAddress) {
    const std::string module = Normalize(moduleName);
    const std::string symbol = functionName ? functionName : "";
    if (!ValidModule(module) || symbol.empty() || symbol.size() >= 260 ||
        symbol.find('\0') != std::string::npos || guestAddress == 0) return false;
    for (const auto& entry : entries_) {
        if (!entry.byOrdinal && entry.module == module && entry.symbol == symbol) return false;
    }
    entries_.push_back({module, symbol, 0, guestAddress, false});
    return true;
}

bool Win32ApiRegistry::RegisterOrdinal(const char* moduleName, std::uint16_t ordinal,
                                       std::uint64_t guestAddress) {
    const std::string module = Normalize(moduleName);
    if (!ValidModule(module) || ordinal == 0 || guestAddress == 0) return false;
    for (const auto& entry : entries_) {
        if (entry.byOrdinal && entry.module == module && entry.ordinal == ordinal) return false;
    }
    entries_.push_back({module, {}, ordinal, guestAddress, true});
    return true;
}

bool Win32ApiRegistry::Resolve(const char* moduleName, const char* functionName,
                               bool byOrdinal, std::uint16_t ordinal,
                               std::uint64_t& guestAddress) const noexcept {
    guestAddress = 0;
    try {
        const std::string module = Normalize(moduleName);
        const std::string symbol = functionName ? functionName : "";
        if (!ValidModule(module) || (!byOrdinal && symbol.empty())) return false;
        for (const auto& entry : entries_) {
            if (entry.module != module || entry.byOrdinal != byOrdinal) continue;
            if (byOrdinal ? entry.ordinal == ordinal : entry.symbol == symbol) {
                guestAddress = entry.address;
                return guestAddress != 0;
            }
        }
    } catch (...) { return false; }
    return false;
}

bool Win32ApiRegistry::ResolveCallback(void* context, const char* moduleName,
                                       const char* functionName, bool byOrdinal,
                                       std::uint16_t ordinal,
                                       std::uint64_t& guestAddress) noexcept {
    if (!context) { guestAddress = 0; return false; }
    return static_cast<const Win32ApiRegistry*>(context)->Resolve(
        moduleName, functionName, byOrdinal, ordinal, guestAddress);
}
}
