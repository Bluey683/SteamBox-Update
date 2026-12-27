#pragma once
#include "Win32ApiRegistry.h"

namespace steambox::win32 {
// Registers the initial x64 KERNEL32 heap, virtual-memory, and error shims.
// Wrappers call host APIs and enforce a limited W^X policy.
bool RegisterKernel32MemoryShims(pe::Win32ApiRegistry& registry) noexcept;
}
