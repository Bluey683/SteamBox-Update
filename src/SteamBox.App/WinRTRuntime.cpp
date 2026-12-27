#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <roapi.h>
#include <winstring.h>
#include "WinRTRuntime.h"
#include <cstdint>

namespace steambox::winrt_runtime {
namespace {
template <typename T>
std::uint64_t AddressOf(T function) noexcept {
    return static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(function));
}

HRESULT WINAPI ShimRoInitialize(RO_INIT_TYPE type) noexcept {
    return ::RoInitialize(type);
}
void WINAPI ShimRoUninitialize() noexcept {
    ::RoUninitialize();
}
HRESULT WINAPI ShimRoGetActivationFactory(HSTRING classId, REFIID iid,
                                          void** factory) noexcept {
    if (!classId || !factory) return E_INVALIDARG;
    *factory = nullptr;
    return ::RoGetActivationFactory(classId, iid, factory);
}
HRESULT WINAPI ShimWindowsCreateString(PCNZWCH source, UINT32 length,
                                       HSTRING* value) noexcept {
    if (!value || (!source && length != 0)) return E_INVALIDARG;
    *value = nullptr;
    return ::WindowsCreateString(source, length, value);
}
HRESULT WINAPI ShimWindowsDeleteString(HSTRING value) noexcept {
    return ::WindowsDeleteString(value);
}
PCWSTR WINAPI ShimWindowsGetStringRawBuffer(HSTRING value,
                                            UINT32* length) noexcept {
    return ::WindowsGetStringRawBuffer(value, length);
}
}

bool RegisterWinRTRuntime(pe::Win32ApiRegistry& registry) noexcept {
    // PE imports can name either the implementation DLL or the API-set contract.
    // Register exact names; the import resolver does not perform API-set mapping.
    try {
        const auto roInitialize = AddressOf(&ShimRoInitialize);
        const auto roUninitialize = AddressOf(&ShimRoUninitialize);
        const auto activationFactory = AddressOf(&ShimRoGetActivationFactory);
        const auto createString = AddressOf(&ShimWindowsCreateString);
        const auto deleteString = AddressOf(&ShimWindowsDeleteString);
        const auto rawBuffer = AddressOf(&ShimWindowsGetStringRawBuffer);

        const char* activationModules[] = {
            "combase.dll", "api-ms-win-core-winrt-l1-1-0.dll"
        };
        for (const auto* module : activationModules) {
            if (!registry.RegisterFunction(module, "RoInitialize", roInitialize) ||
                !registry.RegisterFunction(module, "RoUninitialize", roUninitialize) ||
                !registry.RegisterFunction(module, "RoGetActivationFactory", activationFactory))
                return false;
        }

        const char* stringModules[] = {
            "combase.dll", "api-ms-win-core-winrt-string-l1-1-0.dll"
        };
        for (const auto* module : stringModules) {
            if (!registry.RegisterFunction(module, "WindowsCreateString", createString) ||
                !registry.RegisterFunction(module, "WindowsDeleteString", deleteString) ||
                !registry.RegisterFunction(module, "WindowsGetStringRawBuffer", rawBuffer))
                return false;
        }
        return true;
    } catch (...) {
        return false;
    }
}
}
