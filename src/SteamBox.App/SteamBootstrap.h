#pragma once

#include "SteamStartupGuard.h"

namespace steambox::steam
{
    // Mandatory gate for any future Steam launch path.
    // This deliberately does not create processes or load Steam DLLs.
    class SteamBootstrap final
    {
    public:
        static StartupReport CheckBeforeLaunch(const std::wstring& installDirectory) noexcept;
    };
}
