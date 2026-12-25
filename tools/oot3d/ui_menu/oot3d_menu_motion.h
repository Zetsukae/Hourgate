#pragma once

// How the menus move: values that glide to where they belong, whatever the
// frame rate, and a drawing brought in as a whole.

#include "oot3d_ui/ui_primitives.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace Oot3dNativeGame::Menu {

// The step for a frame that took `seconds`: a slow one, as the first of a menu
// often is, must not swallow the movement.
[[nodiscard]] inline float MotionStep(double seconds) noexcept {
    return std::clamp(static_cast<float>(seconds), 0.0F, 1.0F / 30.0F);
}

// `time` is how long about two thirds of the way takes.
inline float GlideTo(float value, float target, float seconds, float time) noexcept {
    const float next = target + (value - target) * std::exp(-std::max(seconds, 0.0F) / time);
    return std::abs(next - target) < 0.0005F ? target : next;
}

// Fast at first and settling, for 0 to 1.
inline float Settle(float t) noexcept {
    const float left = 1.0F - std::clamp(t, 0.0F, 1.0F);
    return 1.0F - left * left * left;
}

struct Moved {
    float Alpha = 1.0F, X = 0.0F, Y = 0.0F;
    float Scale = 1.0F, CentreX = 0.0F, CentreY = 0.0F;
};

// Moves and fades everything drawn since `from`.
inline void MoveDrawing(std::vector<oot3d::ui::UiPrimitive>& output, std::size_t from, const Moved& by) {
    if (by.Alpha >= 1.0F && by.X == 0.0F && by.Y == 0.0F && by.Scale == 1.0F) return;
    const auto x = [&](float value) { return by.CentreX + (value - by.CentreX) * by.Scale + by.X; };
    const auto y = [&](float value) { return by.CentreY + (value - by.CentreY) * by.Scale + by.Y; };
    for (std::size_t index = from; index < output.size(); ++index) {
        auto& primitive = output[index];
        auto& at = primitive.destination;
        at = {x(at.x), y(at.y), at.width * by.Scale, at.height * by.Scale};
        if (primitive.corners)
            for (auto& corner : *primitive.corners) corner.x = x(corner.x), corner.y = y(corner.y);
        primitive.color.alpha *= std::clamp(by.Alpha, 0.0F, 1.0F);
    }
}

} // namespace Oot3dNativeGame::Menu
