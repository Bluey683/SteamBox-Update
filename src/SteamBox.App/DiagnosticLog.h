#pragma once

#include <Windows.h>
#include <cstdio>

namespace steambox::diagnostics
{
    inline void Info(wchar_t const* message) noexcept
    {
        if (!message) return;
        OutputDebugStringW(L"[SteamBox][INFO] ");
        OutputDebugStringW(message);
        OutputDebugStringW(L"\n");
    }

    inline void Error(wchar_t const* stage, HRESULT result) noexcept
    {
        wchar_t buffer[256]{};
        swprintf_s(buffer, L"[SteamBox][ERROR] %s failed: HRESULT=0x%08X\n",
            stage ? stage : L"Unknown stage", static_cast<unsigned int>(result));
        OutputDebugStringW(buffer);
    }

    inline void HResult(wchar_t const* stage, HRESULT result) noexcept
    {
        if (FAILED(result)) Error(stage, result);
        else Info(stage);
    }
}
