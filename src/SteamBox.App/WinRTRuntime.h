#pragma once
#include "Win32ApiRegistry.h"

namespace steambox::winrt_runtime {
// Registers the native x64 WinRT activation and HSTRING ABI entry points.
// Returned COM interfaces remain subject to Xbox AppContainer/API restrictions.
bool RegisterWinRTRuntime(pe::Win32ApiRegistry& registry) noexcept;
}
