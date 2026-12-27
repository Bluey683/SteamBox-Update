#pragma once

#include <string>
#include <vector>

namespace steambox::steam
{
    // Requested Steam client option tokens. Their support is client-version dependent.
    inline constexpr wchar_t NoCacheArgument[] = L"-nocache";
    inline constexpr wchar_t NoVerifyFilesArgument[] = L"-noverifyfiles";
    inline constexpr wchar_t BigPictureArgument[] = L"-bigpicture";

    // Stores Steam client arguments as individual tokens. This helper does not
    // start Steam or interpret arguments as shell commands.
    class SteamLaunchArgs final
    {
    public:
        bool Set(const std::vector<std::wstring>& arguments, std::wstring& error);
        bool Parse(const std::wstring& commandLine, std::wstring& error);
        const std::vector<std::wstring>& Values() const noexcept { return m_arguments; }

        // Produces a Windows-style command line for a future, permitted launch path.
        static std::wstring BuildCommandLine(
            const std::wstring& executable,
            const std::vector<std::wstring>& arguments);

    private:
        std::vector<std::wstring> m_arguments;
        static bool IsSafeToken(const std::wstring& token) noexcept;
        static std::wstring Quote(const std::wstring& value);
    };
}
