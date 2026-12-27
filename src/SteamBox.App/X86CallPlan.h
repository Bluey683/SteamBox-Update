#pragma once

#include "GuestAbi.h"
#include <cstdint>

namespace steambox::abi
{
    enum class X86ArgumentLocation : std::uint8_t
    {
        Stack,
        ECX,
        EDX
    };

    struct X86CallPlan
    {
        CallingConvention convention{ CallingConvention::Unknown };
        std::uint16_t argumentCount{ 0 };
        std::uint16_t stackArgumentCount{ 0 };
        std::uint16_t stackBytes{ 0 };
        bool callerCleansStack{ false };
        bool valid{ false };
    };

    // Builds metadata for 32-bit x86 call setup. Arguments are described in
    // logical left-to-right order; stack placement is right-to-left at call time.
    X86CallPlan BuildX86CallPlan(CallingConvention convention,
        std::uint16_t argumentCount, bool variadic = false) noexcept;

    X86ArgumentLocation GetX86ArgumentLocation(
        X86CallPlan const& plan, std::uint16_t argumentIndex) noexcept;
}
