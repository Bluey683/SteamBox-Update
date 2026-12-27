#include "UserProfile.h"

#include <cstdlib>
#include <system_error>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#endif

namespace steambox::profile {
namespace {

bool SetEnv(const wchar_t* name, const std::wstring& value) {
#ifdef _WIN32
    return SetEnvironmentVariableW(name, value.c_str()) != 0;
#else
    (void)name;
    (void)value;
    return false;
#endif
}

std::wstring NativePath(const std::filesystem::path& path) {
    return path.lexically_normal().wstring();
}

} // namespace

bool CreateUserProfile(const std::filesystem::path& writable_app_root,
                       UserProfilePaths& output,
                       std::wstring& error) {
    error.clear();

    if (writable_app_root.empty()) {
        error = L"The writable package storage root is empty.";
        return false;
    }

    std::error_code ec;
    const auto base = std::filesystem::absolute(writable_app_root, ec).lexically_normal();
    if (ec) {
        error = L"Could not resolve the package storage root.";
        return false;
    }

    output.root = base / L"UserProfile" / L"Default";
    output.app_data = output.root / L"AppData";
    output.local_app_data = output.app_data / L"Local";
    output.local_low = output.app_data / L"LocalLow";
    output.roaming = output.app_data / L"Roaming";
    output.desktop = output.root / L"Desktop";
    output.documents = output.root / L"Documents";
    output.downloads = output.root / L"Downloads";
    output.saved_games = output.root / L"Saved Games";
    output.pictures = output.root / L"Pictures";
    output.music = output.root / L"Music";
    output.videos = output.root / L"Videos";

    const std::vector<std::filesystem::path> directories = {
        output.local_app_data, output.local_low, output.roaming,
        output.desktop, output.documents, output.downloads,
        output.saved_games, output.pictures, output.music, output.videos
    };

    for (const auto& directory : directories) {
        ec.clear();
        std::filesystem::create_directories(directory, ec);
        if (ec || !std::filesystem::is_directory(directory, ec) || ec) {
            error = L"Failed to create or validate a UserProfile directory.";
            return false;
        }
    }

    return true;
}

bool ApplyProcessEnvironment(const UserProfilePaths& paths,
                             std::wstring& error) {
    error.clear();
#ifdef _WIN32
    const auto root = NativePath(paths.root);
    const auto appdata = NativePath(paths.roaming);
    const auto local = NativePath(paths.local_app_data);

    // HOMEDRIVE/HOMEPATH are set only when the package path has a drive root.
    const auto drive = paths.root.root_name().wstring();
    const auto home_path = paths.root.root_directory().wstring() +
                           paths.root.lexically_relative(paths.root.root_path()).wstring();

    const bool ok =
        SetEnv(L"USERPROFILE", root) &&
        SetEnv(L"APPDATA", appdata) &&
        SetEnv(L"LOCALAPPDATA", local) &&
        (drive.empty() || SetEnv(L"HOMEDRIVE", drive)) &&
        (drive.empty() || SetEnv(L"HOMEPATH", home_path));

    if (!ok) {
        error = L"Could not set one or more process environment variables.";
        return false;
    }
    return true;
#else
    error = L"UserProfile environment mapping is currently implemented for Windows only.";
    return false;
#endif
}

} // namespace steambox::profile
