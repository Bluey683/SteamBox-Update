#pragma once
#include "Win32ApiRegistry.h"

namespace steambox::win32 {
// Registers the initial x64 KERNEL32 heap/error shims. These wrappers use the
// host process heap and are not a sandbox or a complete Win32 implementation.
bool RegisterKernel32MemoryShims(pe::Win32ApiRegistry& registry) noexcept;
}
