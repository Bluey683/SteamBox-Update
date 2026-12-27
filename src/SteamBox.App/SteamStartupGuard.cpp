#include "SteamStartupGuard.h"
#include "DiagnosticLog.h"

namespace steambox::steam
{
    namespace
    {
        StartupReport Failure(StartupCheck status, wchar_t const* detail,
                              DWORD error = ERROR_SUCCESS) noexcept
        {
            StartupReport report;
            report.status = status;
            report.win32Error = error;
            try { report.detail = detail ? detail : L"Steam startup preflight failed."; }
            catch (...) {}
            steambox::diagnostics::Info(L"Steam startup preflight rejected the install.");
            if (error != ERROR_SUCCESS)
                steambox::diagnostics::Win32Error(L"Steam startup preflight", error);
            return report;
        }

        bool IsAmd64Pe(wchar_t const* path, DWORD& error) noexcept
        {
            CREATEFILE2_EXTENDED_PARAMETERS createParams{};
            createParams.dwSize = sizeof(createParams);
            createParams.dwFileAttributes = FILE_ATTRIBUTE_NORMAL;

            // CreateFileW is desktop-only for this UWP target. CreateFile2 is
            // available to the Windows Store app partition.
            HANDLE file = CreateFile2(path, GENERIC_READ,
                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                OPEN_EXISTING, &createParams);
            if (file == INVALID_HANDLE_VALUE)
            {
                error = GetLastError();
                return false;
            }

            IMAGE_DOS_HEADER dos{};
            DWORD read = 0;
            bool valid = ReadFile(file, &dos, sizeof(dos), &read, nullptr) &&
                read == sizeof(dos) && dos.e_magic == IMAGE_DOS_SIGNATURE &&
                dos.e_lfanew >= static_cast<LONG>(sizeof(IMAGE_DOS_HEADER));

            if (valid)
            {
                LARGE_INTEGER offset{};
                offset.QuadPart = dos.e_lfanew;
                valid = SetFilePointerEx(file, offset, nullptr, FILE_BEGIN) != FALSE;
            }

            DWORD signature = 0;
            IMAGE_FILE_HEADER header{};
            if (valid)
                valid = ReadFile(file, &signature, sizeof(signature), &read, nullptr) &&
                    read == sizeof(signature) && signature == IMAGE_NT_SIGNATURE;
            if (valid)
                valid = ReadFile(file, &header, sizeof(header), &read, nullptr) &&
                    read == sizeof(header) && header.Machine == IMAGE_FILE_MACHINE_AMD64;

            if (!valid)
                error = GetLastError();
            CloseHandle(file);
            return valid;
        }
    }

    StartupReport ValidateInstall(const std::wstring& installDirectory) noexcept
    {
        if (installDirectory.empty())
            return Failure(StartupCheck::MissingInstallDirectory, L"Steam install directory was not supplied.");

        try
        {
            std::wstring executable = installDirectory;
            if (executable.back() != L'\\' && executable.back() != L'/')
                executable += L'\\';
            executable += L"steam.exe";

            std::wstring client = installDirectory;
            if (client.back() != L'\\' && client.back() != L'/')
                client += L'\\';
            client += L"steamclient64.dll";

            DWORD attributes = GetFileAttributesW(installDirectory.c_str());
            if (attributes == INVALID_FILE_ATTRIBUTES ||
                (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
                return Failure(StartupCheck::MissingInstallDirectory,
                    L"Steam install directory does not exist or is inaccessible.", GetLastError());

            attributes = GetFileAttributesW(executable.c_str());
            if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY))
                return Failure(StartupCheck::MissingSteamExecutable,
                    L"steam.exe is missing or inaccessible.", GetLastError());

            DWORD error = ERROR_SUCCESS;
            if (!IsAmd64Pe(executable.c_str(), error))
                return Failure(StartupCheck::InvalidSteamExecutable,
                    L"steam.exe is not a readable PE32+ AMD64 executable.", error);

            attributes = GetFileAttributesW(client.c_str());
            if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY))
                return Failure(StartupCheck::MissingSteamClient,
                    L"steamclient64.dll is missing or inaccessible.", GetLastError());

            error = ERROR_SUCCESS;
            if (!IsAmd64Pe(client.c_str(), error))
                return Failure(StartupCheck::InvalidSteamClient,
                    L"steamclient64.dll is not a readable PE32+ AMD64 DLL.", error);

            StartupReport report;
            report.status = StartupCheck::Ready;
            report.detail = L"Required Steam x64 files passed the read-only preflight.";
            steambox::diagnostics::Info(L"Steam startup preflight passed. This does not guarantee Steam can run in UWP.");
            return report;
        }
        catch (...)
        {
            return Failure(StartupCheck::IoError, L"Unexpected error while validating Steam files.");
        }
    }
}
