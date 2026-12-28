#pragma once

#include <Windows.h>
#include <winrt/Windows.Storage.h>
#include <string>
#include <cstdio>

namespace steambox::diagnostics
{
    inline void Write(wchar_t const* message) noexcept
    {
        if (!message) return;
        OutputDebugStringW(message);
        OutputDebugStringW(L"\n");

        // Keep a crash/boot trace in the app's writable LocalState folder.
        // This does not require broad file-system capabilities in the UWP manifest.
        try
        {
            const auto folder = winrt::Windows::Storage::ApplicationData::Current().LocalFolder();
            const std::wstring path = std::wstring(folder.Path().c_str()) + L"\\SteamBox.log";
            OutputDebugStringW((L"[SteamBox] Log path: " + path + L"\\n").c_str());
            HANDLE file = CreateFile2(path.c_str(), FILE_APPEND_DATA,
                FILE_SHARE_READ | FILE_SHARE_WRITE, OPEN_ALWAYS, nullptr);
            if (file == INVALID_HANDLE_VALUE)
            {
                const DWORD error = GetLastError();
                wchar_t failure[160]{};
                swprintf_s(failure, L"[SteamBox] Could not create SteamBox.log. Win32=%lu\\n",
                    static_cast<unsigned long>(error));
                OutputDebugStringW(failure);
                return;
            }

            const int required = WideCharToMultiByte(CP_UTF8, 0, message, -1,
                nullptr, 0, nullptr, nullptr);
            if (required > 1)
            {
                std::string utf8(static_cast<size_t>(required), '\0');
                if (WideCharToMultiByte(CP_UTF8, 0, message, -1,
                    utf8.data(), required, nullptr, nullptr) > 0)
                {
                    DWORD written{};
                    WriteFile(file, utf8.data(), static_cast<DWORD>(required - 1),
                        &written, nullptr);
                    constexpr char newline = '\n';
                    WriteFile(file, &newline, 1, &written, nullptr);
                }
            }
            CloseHandle(file);
        }
        catch (winrt::hresult_error const& error)
        {
            OutputDebugStringW(L"[SteamBox] WinRT error while opening LocalState log: ");
            OutputDebugStringW(error.message().c_str());
            OutputDebugStringW(L"\\n");
        }
        catch (...)
        {
            OutputDebugStringW(L"[SteamBox] Unknown error while writing LocalState log.\\n");
        }
    }

    inline void Info(wchar_t const* message) noexcept
    {
        if (!message) return;
        std::wstring line = L"[SteamBox][INFO] ";
        line += message;
        Write(line.c_str());
    }

    inline void Error(wchar_t const* stage, HRESULT result) noexcept
    {
        wchar_t buffer[256]{};
        swprintf_s(buffer, L"[SteamBox][ERROR] %s failed: HRESULT=0x%08X",
            stage ? stage : L"Unknown stage", static_cast<unsigned int>(result));
        Write(buffer);
    }

    inline void Win32Error(wchar_t const* stage, DWORD error) noexcept
    {
        wchar_t buffer[256]{};
        swprintf_s(buffer, L"[SteamBox][ERROR] %s failed: Win32=%lu (0x%08lX)",
            stage ? stage : L"Unknown stage",
            static_cast<unsigned long>(error), static_cast<unsigned long>(error));
        Write(buffer);
    }

    inline void HResult(wchar_t const* stage, HRESULT result) noexcept
    {
        if (FAILED(result)) Error(stage, result);
        else Info(stage);
    }
}
