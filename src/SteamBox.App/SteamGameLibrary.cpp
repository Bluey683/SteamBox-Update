#include "SteamGameLibrary.h"
#include <Windows.h>
#include <algorithm>

namespace steambox::steam
{
    namespace
    {
        bool FindExecutable(const std::wstring& directory, std::wstring& result, unsigned depth)
        {
            if (depth > 4) return false;
            std::wstring pattern = directory + L"\\*";
            WIN32_FIND_DATAW data{};
            HANDLE find = FindFirstFileW(pattern.c_str(), &data);
            if (find == INVALID_HANDLE_VALUE) return false;

            bool found = false;
            do
            {
                if (wcscmp(data.cFileName, L".") == 0 || wcscmp(data.cFileName, L"..") == 0)
                    continue;
                const std::wstring child = directory + L"\\" + data.cFileName;
                if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                {
                    if (FindExecutable(child, result, depth + 1)) { found = true; break; }
                }
                else
                {
                    const wchar_t* ext = wcsrchr(data.cFileName, L'.');
                    if (ext && _wcsicmp(ext, L".exe") == 0)
                    {
                        result = child;
                        found = true;
                        break;
                    }
                }
            } while (FindNextFileW(find, &data));
            FindClose(find);
            return found;
        }
    }

    GameLibraryScan ScanCommonLibrary(const std::wstring& localFolderPath) noexcept
    {
        GameLibraryScan scan;
        try
        {
            scan.libraryPath = localFolderPath;
            if (!scan.libraryPath.empty() && scan.libraryPath.back() != L'\\')
                scan.libraryPath += L'\\';
            scan.libraryPath += L"Steam\\SteamClient\\steamapps\\common";

            const DWORD attrs = GetFileAttributesW(scan.libraryPath.c_str());
            if (attrs == INVALID_FILE_ATTRIBUTES || !(attrs & FILE_ATTRIBUTE_DIRECTORY))
            {
                scan.win32Error = GetLastError();
                return scan;
            }
            scan.directoryFound = true;

            WIN32_FIND_DATAW data{};
            const std::wstring pattern = scan.libraryPath + L"\\*";
            HANDLE find = FindFirstFileW(pattern.c_str(), &data);
            if (find == INVALID_HANDLE_VALUE)
            {
                scan.win32Error = GetLastError();
                return scan;
            }

            do
            {
                if (!(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
                    wcscmp(data.cFileName, L".") == 0 || wcscmp(data.cFileName, L"..") == 0)
                    continue;

                InstalledGame game;
                game.name = data.cFileName;
                game.directory = scan.libraryPath + L"\\" + data.cFileName;
                game.hasExecutable = FindExecutable(game.directory, game.executable, 0);
                scan.games.push_back(std::move(game));
            } while (FindNextFileW(find, &data));
            FindClose(find);

            std::sort(scan.games.begin(), scan.games.end(),
                [](const InstalledGame& a, const InstalledGame& b)
                { return _wcsicmp(a.name.c_str(), b.name.c_str()) < 0; });
        }
        catch (...)
        {
            scan.win32Error = ERROR_NOT_ENOUGH_MEMORY;
        }
        return scan;
    }
}
