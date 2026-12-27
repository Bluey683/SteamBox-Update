#pragma once

#include <Windows.h>
#include <string>

namespace steambox::steam
{
    enum class StartupCheck
    {
        Ready,
        MissingInstallDirectory,
        MissingSteamExecutable,
        InvalidSteamExecutable,
        MissingSteamClient,
        InvalidSteamClient,
        IoError
    };

    struct StartupReport
    {
        StartupCheck status{ StartupCheck::IoError };
        DWORD win32Error{ ERROR_SUCCESS };
        std::wstring detail;
        bool CanContinue() const noexcept { return status == StartupCheck::Ready; }
    };

    // Performs a read-only preflight. It never loads DLLs or starts Steam.
    StartupReport ValidateInstall(const std::wstring& installDirectory) noexcept;
}
