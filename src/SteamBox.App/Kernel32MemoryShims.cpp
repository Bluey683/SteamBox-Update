#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include "Kernel32MemoryShims.h"
#include <cstdint>

namespace steambox::win32 {
namespace {
HANDLE WINAPI ShimGetProcessHeap() noexcept {
    return ::GetProcessHeap();
}
LPVOID WINAPI ShimHeapAlloc(HANDLE heap, DWORD flags, SIZE_T bytes) noexcept {
    constexpr DWORD allowed = HEAP_ZERO_MEMORY;
    if ((flags & ~allowed) != 0) {
        ::SetLastError(ERROR_INVALID_PARAMETER);
        return nullptr;
    }
    return ::HeapAlloc(heap, flags, bytes);
}
BOOL WINAPI ShimHeapFree(HANDLE heap, DWORD flags, LPVOID memory) noexcept {
    if (flags != 0) {
        ::SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    return ::HeapFree(heap, flags, memory);
}
LPVOID WINAPI ShimHeapReAlloc(HANDLE heap, DWORD flags, LPVOID memory,
                              SIZE_T bytes) noexcept {
    constexpr DWORD allowed = HEAP_ZERO_MEMORY;
    if ((flags & ~allowed) != 0) {
        ::SetLastError(ERROR_INVALID_PARAMETER);
        return nullptr;
    }
    return ::HeapReAlloc(heap, flags, memory, bytes);
}
SIZE_T WINAPI ShimHeapSize(HANDLE heap, DWORD flags, LPCVOID memory) noexcept {
    if (flags != 0) {
        ::SetLastError(ERROR_INVALID_PARAMETER);
        return static_cast<SIZE_T>(-1);
    }
    return ::HeapSize(heap, flags, memory);
}
bool IsAllowedProtection(DWORD protection) noexcept {
    switch (protection) {
    case PAGE_NOACCESS:
    case PAGE_READONLY:
    case PAGE_READWRITE:
    case PAGE_EXECUTE:
    case PAGE_EXECUTE_READ:
        return true;
    default:
        return false; // In particular, reject writable+executable pages.
    }
}
LPVOID WINAPI ShimVirtualAlloc(LPVOID address, SIZE_T size, DWORD allocationType,
                               DWORD protection) noexcept {
    constexpr DWORD allowedType = MEM_COMMIT | MEM_RESERVE;
    if (size == 0 || allocationType == 0 || (allocationType & ~allowedType) != 0 ||
        !IsAllowedProtection(protection)) {
        ::SetLastError(ERROR_INVALID_PARAMETER);
        return nullptr;
    }
    return ::VirtualAlloc(address, size, allocationType, protection);
}
BOOL WINAPI ShimVirtualFree(LPVOID address, SIZE_T size, DWORD freeType) noexcept {
    if (!address || (freeType != MEM_RELEASE && freeType != MEM_DECOMMIT) ||
        (freeType == MEM_RELEASE && size != 0) ||
        (freeType == MEM_DECOMMIT && size == 0)) {
        ::SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    return ::VirtualFree(address, size, freeType);
}
BOOL WINAPI ShimVirtualProtect(LPVOID address, SIZE_T size, DWORD newProtection,
                               PDWORD oldProtection) noexcept {
    if (!address || size == 0 || !oldProtection || !IsAllowedProtection(newProtection)) {
        ::SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    return ::VirtualProtect(address, size, newProtection, oldProtection);
}
DWORD WINAPI ShimGetLastError() noexcept {
    return ::GetLastError();
}
void WINAPI ShimSetLastError(DWORD error) noexcept {
    ::SetLastError(error);
}
template <typename T>
std::uint64_t AddressOf(T function) noexcept {
    return static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(function));
}
}

bool RegisterKernel32MemoryShims(pe::Win32ApiRegistry& registry) noexcept {
    // x64 package/runtime only: guest and host use the same pointer width and ABI.
    try {
        return registry.RegisterFunction("KERNEL32.dll", "GetProcessHeap", AddressOf(&ShimGetProcessHeap)) &&
               registry.RegisterFunction("KERNEL32.dll", "HeapAlloc", AddressOf(&ShimHeapAlloc)) &&
               registry.RegisterFunction("KERNEL32.dll", "HeapFree", AddressOf(&ShimHeapFree)) &&
               registry.RegisterFunction("KERNEL32.dll", "HeapReAlloc", AddressOf(&ShimHeapReAlloc)) &&
               registry.RegisterFunction("KERNEL32.dll", "HeapSize", AddressOf(&ShimHeapSize)) &&
               registry.RegisterFunction("KERNEL32.dll", "VirtualAlloc", AddressOf(&ShimVirtualAlloc)) &&
               registry.RegisterFunction("KERNEL32.dll", "VirtualFree", AddressOf(&ShimVirtualFree)) &&
               registry.RegisterFunction("KERNEL32.dll", "VirtualProtect", AddressOf(&ShimVirtualProtect)) &&
               registry.RegisterFunction("KERNEL32.dll", "GetLastError", AddressOf(&ShimGetLastError)) &&
               registry.RegisterFunction("KERNEL32.dll", "SetLastError", AddressOf(&ShimSetLastError));
    } catch (...) {
        return false;
    }
}
}
