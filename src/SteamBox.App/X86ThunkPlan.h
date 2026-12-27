#pragma once

#include "X86CallPlan.h"
#include <cstdint>

namespace steambox::abi
{
    // A deliberately narrow bridge description. It does not emit executable
    // code; a runtime backend must consume this plan and validate its target.
    enum class X86ValueKind : std::uint8_t
    {
        UInt32,
        Int32,
        Pointer32
    };

    enum class X64ArgumentLocation : std::uint8_t
    {
        RCX, RDX, R8, R9, Stack
    };

    struct X86ThunkArgument
    {
        X86ValueKind kind{ X86ValueKind::UInt32 };
        X86ArgumentLocation guestLocation{ X86ArgumentLocation::Stack };
        X64ArgumentLocation hostLocation{ X64ArgumentLocation::Stack };
        std::uint16_t hostStackOffset{ 0 };
    };

    struct X86ThunkPlan
    {
        CallingConvention guestConvention{ CallingConvention::Unknown };
        std::uint16_t argumentCount{ 0 };
        std::uint16_t hostStackBytes{ 0 };
        std::uint16_t guestStackBytes{ 0 };
        bool guestCallerCleansStack{ false };
        bool valid{ false };
    };

    // Builds a metadata-only x86-to-Windows-x64 marshalling plan.
    // Arguments are supplied in logical left-to-right order.
    bool BuildX86ThunkPlan(CallingConvention convention,
        X86ValueKind const* argumentKinds, std::uint16_t argumentCount,
        bool variadic, X86ThunkPlan& plan,
        X86ThunkArgument* arguments, std::uint16_t argumentCapacity) noexcept;
}
