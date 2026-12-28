#pragma once

#include "DiagnosticLog.h"
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.ApplicationModel.h>
#include <fileapifromapp.h>
#include <array>
#include <string>

namespace steambox::runtime
{
    struct RuntimeFile
    {
        wchar_t const* relativePath;
        wchar_t const* component;
    };

    // Inventory only: this checks whether the optional x64 runtime payloads are
    // present in the installed package. It does not load or execute third-party DLLs.
    inline void InspectPackagedRuntime() noexcept
    {
        try
        {
            const auto root = winrt::Windows::ApplicationModel::Package::Current()
                .InstalledLocation().Path();
            const std::wstring base(root.c_str());

            constexpr std::array<RuntimeFile, 12> files{{
                { L"Runtime\\Mesa3D\\opengl32.dll", L"Mesa3D OpenGL" },
                { L"Runtime\\Mesa3D\\libgallium_wgl.dll", L"Mesa3D Gallium WGL" },
                { L"Runtime\\Mesa3D\\libglapi.dll", L"Mesa3D GL API" },
                { L"Runtime\\Mesa3D\\z-1.dll", L"Mesa3D zlib dependency" },
                { L"Runtime\\Mesa3D\\dxil.dll", L"Mesa3D DXIL dependency" },
                { L"Runtime\\Mesa3D\\vccorlib140.dll", L"Mesa3D VC runtime" },
                { L"Runtime\\Mesa3D\\msvcp140.dll", L"Mesa3D C++ runtime" },
                { L"Runtime\\Mesa3D\\vcruntime140.dll", L"Mesa3D C runtime" },
                { L"Runtime\\GLFW\\glfw.dll", L"GLFW" },
                { L"Runtime\\SDL2\\SDL2.dll", L"SDL2" },
                { L"Runtime\\SDL3\\SDL3.dll", L"SDL3" },
                { L"Runtime\\README.md", L"Runtime package layout marker" }
            }};

            Info(L"Inspecting optional graphics and input runtime payloads.");
            for (const auto& file : files)
            {
                const std::wstring path = base + L"\\" + file.relativePath;
                WIN32_FILE_ATTRIBUTE_DATA attributes{};
                const bool present = GetFileAttributesExFromAppW(
                    path.c_str(), GetFileExInfoStandard, &attributes) != FALSE;
                std::wstring line = L"[Runtime] ";
                line += file.component;
                line += present ? L": present." : L": not packaged.";
                Info(line.c_str());
            }

            Info(L"Vulkan DZN is intentionally not included in this Xbox runtime configuration.");
        }
        catch (winrt::hresult_error const& error)
        {
            Info(L"Could not inspect packaged runtime files; package storage lookup failed.");
            Info(error.message().c_str());
        }
        catch (...)
        {
            Info(L"Could not inspect packaged runtime files due to an unexpected error.");
        }
    }
}
