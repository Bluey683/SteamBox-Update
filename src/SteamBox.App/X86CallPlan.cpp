#include "X86CallPlan.h"

namespace steambox::abi
{
    X86CallPlan BuildX86CallPlan(CallingConvention convention,
        std::uint16_t argumentCount, bool variadic) noexcept
    {
        X86CallPlan plan{};
        plan.convention = convention;
        plan.argumentCount = argumentCount;

        if (argumentCount > 16383 ||
            (convention != CallingConvention::Cdecl &&
            convention != CallingConvention::Stdcall &&
            convention != CallingConvention::Thiscall &&
            convention != CallingConvention::Fastcall))
            return plan;

        // Variadic x86 functions use caller cleanup; thiscall/fastcall
        // register-argument rules are not assumed for variadic signatures.
        if (variadic && convention != CallingConvention::Cdecl)
            return plan;

        std::uint16_t registerArguments = 0;
        if (!variadic && convention == CallingConvention::Thiscall && argumentCount)
            registerArguments = 1;
        else if (!variadic && convention == CallingConvention::Fastcall)
            registerArguments = argumentCount < 2 ? argumentCount : 2;

        plan.stackArgumentCount = static_cast<std::uint16_t>(argumentCount - registerArguments);
        plan.stackBytes = static_cast<std::uint16_t>(plan.stackArgumentCount * 4u);
        plan.callerCleansStack = convention == CallingConvention::Cdecl || variadic;
        plan.valid = true;
        return plan;
    }

    X86ArgumentLocation GetX86ArgumentLocation(
        X86CallPlan const& plan, std::uint16_t argumentIndex) noexcept
    {
        if (!plan.valid || argumentIndex >= plan.argumentCount)
            return X86ArgumentLocation::Stack;

        if (plan.convention == CallingConvention::Thiscall && argumentIndex == 0)
            return X86ArgumentLocation::ECX;

        if (plan.convention == CallingConvention::Fastcall)
        {
            if (argumentIndex == 0) return X86ArgumentLocation::ECX;
            if (argumentIndex == 1) return X86ArgumentLocation::EDX;
        }

        return X86ArgumentLocation::Stack;
    }
}
