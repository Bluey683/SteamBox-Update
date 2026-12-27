#pragma once

#include <Windows.h>

namespace steambox::win32
{
    enum class PresentationMode
    {
        Fit,       // Preserve aspect ratio; letterbox/pillarbox as needed.
        Fill,      // Fill the screen; crop source edges as needed.
        Stretch,   // Fill the screen and allow aspect-ratio distortion.
        IntegerFit // Preserve aspect ratio using an integer scale when possible.
    };

    struct PresentationRects
    {
        RECT source{};
        RECT destination{};
    };

    // Computes source and destination rectangles for presenting a virtual
    // game window inside the Xbox app's single CoreWindow surface.
    // This is geometry only; a renderer must apply the rectangles.
    bool CalculatePresentation(RECT const& sourceBounds,
        RECT const& screenBounds, PresentationMode mode,
        PresentationRects* result) noexcept;
}
