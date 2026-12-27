#include "UserProfile.h"

#include <system_error>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <winrt/Windows.Storage.h>
#endif

namespace steambox::profile {
namespace {
#ifdef _WIN32
bool SetEnv(const wchar_t* name, const std::wstring& value) {
    return !value.empty() && SetEnvironmentVariableW(name, value.c_str()) != 0;
}

std::wstring NativePath(const std::filesystem::path& path) {
    return path.lexically_normal().wstring();
}
#endif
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
    output.temp = output.local_app_data / L"Temp";
    output.desktop = output.root / L"Desktop";
    output.documents = output.root / L"Documents";
    output.downloads = output.root / L"Downloads";
    output.saved_games = output.root / L"Saved Games";
    output.pictures = output.root / L"Pictures";
    output.music = output.root / L"Music";
    output.videos = output.root / L"Videos";

    const std::filesystem::path directories[] = {
        output.local_app_data, output.local_low, output.roaming, output.temp,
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

#ifdef _WIN32
winrt::Windows::Foundation::IAsyncOperation<UserProfileResult>
CreateXboxUserProfileAsync() {
    using namespace winrt::Windows::Storage;
    UserProfileResult result;

    try {
        const StorageFolder localFolder = ApplicationData::Current().LocalFolder();
        const StorageFolder profileContainer =
            co_await localFolder.CreateFolderAsync(
                L"UserProfile", CreationCollisionOption::OpenIfExists);
        const StorageFolder root =
            co_await profileContainer.CreateFolderAsync(
                L"Default", CreationCollisionOption::OpenIfExists);
        const StorageFolder appData =
            co_await root.CreateFolderAsync(
                L"AppData", CreationCollisionOption::OpenIfExists);

        const StorageFolder local =
            co_await appData.CreateFolderAsync(
                L"Local", CreationCollisionOption::OpenIfExists);
        const StorageFolder localLow =
            co_await appData.CreateFolderAsync(
                L"LocalLow", CreationCollisionOption::OpenIfExists);
        const StorageFolder roaming =
            co_await appData.CreateFolderAsync(
                L"Roaming", CreationCollisionOption::OpenIfExists);
        const StorageFolder temp =
            co_await local.CreateFolderAsync(
                L"Temp", CreationCollisionOption::OpenIfExists);

        const StorageFolder desktop =
            co_await root.CreateFolderAsync(
                L"Desktop", CreationCollisionOption::OpenIfExists);
        const StorageFolder documents =
            co_await root.CreateFolderAsync(
                L"Documents", CreationCollisionOption::OpenIfExists);
        const StorageFolder downloads =
            co_await root.CreateFolderAsync(
                L"Downloads", CreationCollisionOption::OpenIfExists);
        const StorageFolder savedGames =
            co_await root.CreateFolderAsync(
                L"Saved Games", CreationCollisionOption::OpenIfExists);
        const StorageFolder pictures =
            co_await root.CreateFolderAsync(
                L"Pictures", CreationCollisionOption::OpenIfExists);
        const StorageFolder music =
            co_await root.CreateFolderAsync(
                L"Music", CreationCollisionOption::OpenIfExists);
        const StorageFolder videos =
            co_await root.CreateFolderAsync(
                L"Videos", CreationCollisionOption::OpenIfExists);

        result.paths.root = root.Path().c_str();
        result.paths.app_data = appData.Path().c_str();
        result.paths.local_app_data = local.Path().c_str();
        result.paths.local_low = localLow.Path().c_str();
        result.paths.roaming = roaming.Path().c_str();
        result.paths.temp = temp.Path().c_str();
        result.paths.desktop = desktop.Path().c_str();
        result.paths.documents = documents.Path().c_str();
        result.paths.downloads = downloads.Path().c_str();
        result.paths.saved_games = savedGames.Path().c_str();
        result.paths.pictures = pictures.Path().c_str();
        result.paths.music = music.Path().c_str();
        result.paths.videos = videos.Path().c_str();
        result.success = true;
    } catch (const winrt::hresult_error& exception) {
        result.error = exception.message().c_str();
    } catch (...) {
        result.error = L"Unexpected error while creating the Xbox UserProfile.";
    }
    co_return result;
}
#endif

bool ApplyProcessEnvironment(const UserProfilePaths& paths,
                             std::wstring& error) {
    error.clear();
#ifdef _WIN32
    const bool ok =
        SetEnv(L"USERPROFILE", NativePath(paths.root)) &&
        SetEnv(L"APPDATA", NativePath(paths.roaming)) &&
        SetEnv(L"LOCALAPPDATA", NativePath(paths.local_app_data)) &&
        SetEnv(L"TEMP", NativePath(paths.temp)) &&
        SetEnv(L"TMP", NativePath(paths.temp));

    if (!ok) {
        error = L"Could not set one or more process environment variables.";
        return false;
    }
    return true;
#else
    (void)paths;
    error = L"UserProfile environment mapping is currently implemented for Windows only.";
    return false;
#endif
}

} // namespace steambox::profile
