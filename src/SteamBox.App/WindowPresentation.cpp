#include "WindowPresentation.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace steambox::win32
{
    namespace
    {
        bool GetSize(RECT const& rect, std::int64_t& width,
            std::int64_t& height) noexcept
        {
            width = static_cast<std::int64_t>(rect.right) - rect.left;
            height = static_cast<std::int64_t>(rect.bottom) - rect.top;
            return width > 0 && height > 0;
        }

        LONG ClampRound(double value) noexcept
        {
            value = std::round(value);
            value = (std::max)(static_cast<double>((std::numeric_limits<LONG>::min)()),
                (std::min)(value, static_cast<double>((std::numeric_limits<LONG>::max)())));
            return static_cast<LONG>(value);
        }
    }

    bool CalculatePresentation(RECT const& sourceBounds,
        RECT const& screenBounds, PresentationMode mode,
        PresentationRects* result) noexcept
    {
        if (!result)
            return false;

        std::int64_t sourceWidth{}, sourceHeight{}, screenWidth{}, screenHeight{};
        if (!GetSize(sourceBounds, sourceWidth, sourceHeight) ||
            !GetSize(screenBounds, screenWidth, screenHeight))
            return false;

        PresentationRects computed{};
        computed.source = sourceBounds;
        computed.destination = screenBounds;

        if (mode == PresentationMode::Stretch)
        {
            *result = computed;
            return true;
        }

        const double scaleX = static_cast<double>(screenWidth) / sourceWidth;
        const double scaleY = static_cast<double>(screenHeight) / sourceHeight;
        double scale = mode == PresentationMode::Fill
            ? (std::max)(scaleX, scaleY)
            : (std::min)(scaleX, scaleY);

        if (mode == PresentationMode::IntegerFit && scale >= 1.0)
            scale = (std::max)(1.0, std::floor(scale));

        if (mode == PresentationMode::Fit || mode == PresentationMode::IntegerFit)
        {
            const auto width = ClampRound(sourceWidth * scale);
            const auto height = ClampRound(sourceHeight * scale);
            const auto left = static_cast<std::int64_t>(screenBounds.left) +
                (screenWidth - width) / 2;
            const auto top = static_cast<std::int64_t>(screenBounds.top) +
                (screenHeight - height) / 2;
            if (left < (std::numeric_limits<LONG>::min)() ||
                top < (std::numeric_limits<LONG>::min)() ||
                left + width > (std::numeric_limits<LONG>::max)() ||
                top + height > (std::numeric_limits<LONG>::max)())
                return false;
            computed.destination = RECT{ static_cast<LONG>(left),
                static_cast<LONG>(top), static_cast<LONG>(left + width),
                static_cast<LONG>(top + height) };
        }
        else if (mode == PresentationMode::Fill)
        {
            const double visibleWidth = screenWidth / scale;
            const double visibleHeight = screenHeight / scale;
            const double cropX = (sourceWidth - visibleWidth) / 2.0;
            const double cropY = (sourceHeight - visibleHeight) / 2.0;
            const auto left = ClampRound(sourceBounds.left + cropX);
            const auto top = ClampRound(sourceBounds.top + cropY);
            const auto right = ClampRound(left + visibleWidth);
            const auto bottom = ClampRound(top + visibleHeight);
            if (right <= left || bottom <= top)
                return false;
            computed.source = RECT{ left, top, right, bottom };
        }
        else
        {
            return false;
        }

        *result = computed;
        return true;
    }
}
