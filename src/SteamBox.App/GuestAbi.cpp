#include "GuestAbi.h"

namespace steambox::abi
{
    GuestAbi ClassifyImageAbi(steambox::pe::ImageInfo const& image) noexcept
    {
        GuestAbi result{};
        if (!image.valid)
            return result;

        result.format = image.format;
        result.machine = image.machine;

        if (image.format == steambox::pe::Format::PE32Plus)
        {
            if (image.machine != steambox::pe::Machine::X64)
            {
                result.status = Status::FormatMachineMismatch;
                return result;
            }

            result.defaultConvention = CallingConvention::WindowsX64;
            result.pointerSize = 8;
            result.stackAlignment = 16;
            result.nativeHostCallable = true;
            result.status = Status::SupportedNativeX64;
            return result;
        }

        if (image.format == steambox::pe::Format::PE32)
        {
            if (image.machine != steambox::pe::Machine::X86)
            {
                result.status = Status::FormatMachineMismatch;
                return result;
            }

            // x86 PE metadata cannot distinguish cdecl/stdcall/thiscall/fastcall
            // for every imported function. Require explicit convention metadata.
            result.defaultConvention = CallingConvention::Unknown;
            result.pointerSize = 4;
            result.stackAlignment = 4;
            result.nativeHostCallable = false;
            result.status = Status::RequiresX86Translator;
            return result;
        }

        result.status = Status::UnsupportedArchitecture;
        return result;
    }

    bool IsValidCallingConvention(GuestAbi const& abi,
        CallingConvention convention) noexcept
    {
        if (abi.status == Status::SupportedNativeX64)
            return convention == CallingConvention::WindowsX64 ||
                convention == CallingConvention::Unknown;

        if (abi.status != Status::RequiresX86Translator)
            return false;

        return convention == CallingConvention::Cdecl ||
            convention == CallingConvention::Stdcall ||
            convention == CallingConvention::Thiscall ||
            convention == CallingConvention::Fastcall;
    }
}
