#include "SteamLaunchArgs.h"

namespace steambox::steam
{
    bool SteamLaunchArgs::IsSafeToken(const std::wstring& token) noexcept
    {
        if (token.empty())
            return false;

        for (wchar_t ch : token)
        {
            if (ch == L'\0' || ch == L'\r' || ch == L'\n')
                return false;
        }
        return true;
    }

    bool SteamLaunchArgs::Set(
        const std::vector<std::wstring>& arguments,
        std::wstring& error)
    {
        for (const auto& argument : arguments)
        {
            if (!IsSafeToken(argument))
            {
                error = L"Steam arguments cannot contain empty tokens or line breaks.";
                return false;
            }
        }

        m_arguments = arguments;
        error.clear();
        return true;
    }

    bool SteamLaunchArgs::Parse(
        const std::wstring& commandLine,
        std::wstring& error)
    {
        std::vector<std::wstring> parsed;
        std::wstring token;
        bool quoted = false;
        bool tokenStarted = false;

        for (size_t i = 0; i < commandLine.size();)
        {
            if (!quoted && (commandLine[i] == L' ' || commandLine[i] == L'\t'))
            {
                if (tokenStarted)
                {
                    parsed.push_back(token);
                    token.clear();
                    tokenStarted = false;
                }
                ++i;
                continue;
            }

            size_t slashCount = 0;
            while (i < commandLine.size() && commandLine[i] == L'\\')
            {
                ++slashCount;
                ++i;
            }

            if (i < commandLine.size() && commandLine[i] == L'"')
            {
                token.append(slashCount / 2, L'\\');
                if ((slashCount % 2) != 0)
                {
                    token.push_back(L'"');
                }
                else
                {
                    quoted = !quoted;
                }
                tokenStarted = true;
                ++i;
                continue;
            }

            token.append(slashCount, L'\\');
            if (i < commandLine.size())
            {
                token.push_back(commandLine[i]);
                tokenStarted = true;
                ++i;
            }
        }

        if (quoted)
        {
            error = L"Steam arguments contain an unmatched quote.";
            return false;
        }

        if (tokenStarted)
            parsed.push_back(token);

        return Set(parsed, error);
    }

    std::wstring SteamLaunchArgs::Quote(const std::wstring& value)
    {
        if (value.find_first_of(L" \t\n\v\"") == std::wstring::npos)
            return value;

        std::wstring result = L"\"";
        size_t slashes = 0;
        for (wchar_t ch : value)
        {
            if (ch == L'\\')
            {
                ++slashes;
            }
            else if (ch == L'"')
            {
                result.append(slashes * 2 + 1, L'\\');
                result.push_back(L'"');
                slashes = 0;
            }
            else
            {
                result.append(slashes, L'\\');
                slashes = 0;
                result.push_back(ch);
            }
        }
        result.append(slashes * 2, L'\\');
        result.push_back(L'"');
        return result;
    }

    std::wstring SteamLaunchArgs::BuildCommandLine(
        const std::wstring& executable,
        const std::vector<std::wstring>& arguments)
    {
        if (executable.empty())
            return {};

        std::wstring commandLine = Quote(executable);
        for (const auto& argument : arguments)
        {
            if (!IsSafeToken(argument))
                return {};

            commandLine.push_back(L' ');
            commandLine += Quote(argument);
        }
        return commandLine;
    }
}
