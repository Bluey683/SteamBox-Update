#pragma once
#include <Windows.h>
#include <string>
#include <vector>

namespace steambox::steam
{
    struct InstalledGame
    {
        std::wstring name;
        std::wstring directory;
        std::wstring executable;
        bool hasExecutable{};
    };

    struct GameLibraryScan
    {
        std::wstring libraryPath;
        std::vector<InstalledGame> games;
        DWORD win32Error{};
        bool directoryFound{};
    };

    // Scans only SteamBox's app-local Steam library. It does not access arbitrary drives.
    GameLibraryScan ScanCommonLibrary(const std::wstring& localFolderPath) noexcept;
}
