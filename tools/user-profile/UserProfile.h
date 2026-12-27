#pragma once

#include <filesystem>
#include <string>

#ifdef _WIN32
#include <winrt/Windows.Foundation.h>
#endif

namespace steambox::profile {

struct UserProfilePaths {
    std::filesystem::path root;
    std::filesystem::path app_data;
    std::filesystem::path local_app_data;
    std::filesystem::path local_low;
    std::filesystem::path roaming;
    std::filesystem::path temp;
    std::filesystem::path desktop;
    std::filesystem::path documents;
    std::filesystem::path downloads;
    std::filesystem::path saved_games;
    std::filesystem::path pictures;
    std::filesystem::path music;
    std::filesystem::path videos;
};

struct UserProfileResult {
    bool success{false};
    UserProfilePaths paths;
    std::wstring error;
};

#ifdef _WIN32
winrt::Windows::Foundation::IAsyncOperation<UserProfileResult>
CreateXboxUserProfileAsync();
#endif

bool CreateUserProfile(const std::filesystem::path& writable_app_root,
                       UserProfilePaths& output,
                       std::wstring& error);

bool ApplyProcessEnvironment(const UserProfilePaths& paths,
                             std::wstring& error);

} // namespace steambox::profile
