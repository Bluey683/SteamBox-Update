#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace steambox::profile {

struct UserProfilePaths {
    std::filesystem::path root;
    std::filesystem::path app_data;
    std::filesystem::path local_app_data;
    std::filesystem::path local_low;
    std::filesystem::path roaming;
    std::filesystem::path desktop;
    std::filesystem::path documents;
    std::filesystem::path downloads;
    std::filesystem::path saved_games;
    std::filesystem::path pictures;
    std::filesystem::path music;
    std::filesystem::path videos;
};

// Creates the Windows-like directory tree beneath an app-writable root.
// The caller must pass a path obtained from the Xbox/UWP package storage API.
bool CreateUserProfile(const std::filesystem::path& writable_app_root,
                       UserProfilePaths& output,
                       std::wstring& error);

// Sets process environment variables. Child processes inherit these values
// when launched normally. This does not implement Known Folder API redirection.
bool ApplyProcessEnvironment(const UserProfilePaths& paths,
                             std::wstring& error);

} // namespace steambox::profile
