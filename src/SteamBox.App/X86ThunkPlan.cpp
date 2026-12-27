#include "X86ThunkPlan.h"

namespace steambox::abi
{
    bool BuildX86ThunkPlan(CallingConvention convention,
        X86ValueKind const* argumentKinds, std::uint16_t argumentCount,
        bool variadic, X86ThunkPlan& plan,
        X86ThunkArgument* arguments, std::uint16_t argumentCapacity) noexcept
    {
        plan = {};
        if ((!argumentKinds && argumentCount) ||
            (!arguments && argumentCount) ||
            argumentCapacity < argumentCount ||
            argumentCount > 256 ||
            (convention != CallingConvention::Cdecl &&
             convention != CallingConvention::Stdcall &&
             convention != CallingConvention::Thiscall &&
             convention != CallingConvention::Fastcall) ||
            (variadic && convention != CallingConvention::Cdecl))
            return false;

        const auto guest = BuildX86CallPlan(convention, argumentCount, variadic);
        if (!guest.valid)
            return false;

        // This first bridge supports only 32-bit integer/pointer scalar values.
        // Floating-point, aggregates, vector arguments and hidden return buffers
        // require explicit signature metadata and are rejected for now.
        for (std::uint16_t i = 0; i < argumentCount; ++i)
        {
            if (argumentKinds[i] != X86ValueKind::UInt32 &&
                argumentKinds[i] != X86ValueKind::Int32 &&
                argumentKinds[i] != X86ValueKind::Pointer32)
                return false;
        }

        std::uint16_t stackIndex = 0;
        for (std::uint16_t i = 0; i < argumentCount; ++i)
        {
            arguments[i].kind = argumentKinds[i];
            arguments[i].guestLocation = GetX86ArgumentLocation(guest, i);
            if (i == 0) arguments[i].hostLocation = X64ArgumentLocation::RCX;
            else if (i == 1) arguments[i].hostLocation = X64ArgumentLocation::RDX;
            else if (i == 2) arguments[i].hostLocation = X64ArgumentLocation::R8;
            else if (i == 3) arguments[i].hostLocation = X64ArgumentLocation::R9;
            else
            {
                arguments[i].hostLocation = X64ArgumentLocation::Stack;
                // Windows x64 has 32 bytes of shadow space before stack args.
                arguments[i].hostStackOffset = static_cast<std::uint16_t>(40u + stackIndex * 8u);
                ++stackIndex;
            }
        }

        plan.guestConvention = convention;
        plan.argumentCount = argumentCount;
        plan.hostStackBytes = static_cast<std::uint16_t>(32u + stackIndex * 8u);
        // Keep 16-byte alignment at the call boundary.
        plan.hostStackBytes = static_cast<std::uint16_t>((plan.hostStackBytes + 15u) & ~15u);
        plan.guestStackBytes = guest.stackBytes;
        plan.guestCallerCleansStack = guest.callerCleansStack;
        plan.valid = true;
        return true;
    }
}
