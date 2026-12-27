#pragma once

#include "PEImageInfo.h"
#include <cstdint>

namespace steambox::abi
{
    enum class CallingConvention : std::uint8_t
    {
        Unknown,
        WindowsX64,
        Cdecl,
        Stdcall,
        Thiscall,
        Fastcall
    };

    enum class Status : std::uint8_t
    {
        InvalidImage,
        SupportedNativeX64,
        RequiresX86Translator,
        UnsupportedArchitecture,
        FormatMachineMismatch
    };

    struct GuestAbi
    {
        steambox::pe::Format format{ steambox::pe::Format::Unknown };
        steambox::pe::Machine machine{ steambox::pe::Machine::Unknown };
        CallingConvention defaultConvention{ CallingConvention::Unknown };
        std::uint8_t pointerSize{ 0 };
        std::uint8_t stackAlignment{ 0 };
        bool nativeHostCallable{ false };
        Status status{ Status::InvalidImage };
    };

    // Classifies the PE ABI family only. PE headers do not identify the
    // calling convention of every individual x86 function.
    GuestAbi ClassifyImageAbi(steambox::pe::ImageInfo const& image) noexcept;

    // Explicit per-function convention metadata for future x86 thunk generation.
    bool IsValidCallingConvention(GuestAbi const& abi,
        CallingConvention convention) noexcept;
}
