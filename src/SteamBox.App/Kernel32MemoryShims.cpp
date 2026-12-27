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
               registry.RegisterFunction("KERNEL32.dll", "GetLastError", AddressOf(&ShimGetLastError)) &&
               registry.RegisterFunction("KERNEL32.dll", "SetLastError", AddressOf(&ShimSetLastError));
    } catch (...) {
        return false;
    }
}
}
