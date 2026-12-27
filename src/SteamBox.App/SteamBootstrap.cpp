#include "SteamBootstrap.h"
#include "DiagnosticLog.h"

namespace steambox::steam
{
    StartupReport SteamBootstrap::CheckBeforeLaunch(
        const std::wstring& installDirectory) noexcept
    {
        steambox::diagnostics::Info(L"Steam bootstrap: running read-only preflight.");
        StartupReport report = ValidateInstall(installDirectory);
        if (!report.CanContinue())
        {
            steambox::diagnostics::Info(L"Steam bootstrap: launch blocked; preflight did not pass.");
            return report;
        }

        steambox::diagnostics::Info(L"Steam bootstrap: preflight passed. Process launch remains disabled until Xbox/UWP compatibility is validated.");
        return report;
    }
}
