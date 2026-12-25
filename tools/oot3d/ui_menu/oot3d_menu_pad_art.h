#pragma once

// The controller of the pause menu's controls page: TriAevum's own line
// drawing, made by pad/draw_pad.py, with the left stick above the cross or below
// it. Its face buttons are blank and the caller letters them; the PlayStation
// one carries the four symbols, painted here.

#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace Oot3dNativeGame::Menu {

enum class PadShape : std::uint8_t { StickAbove, CrossAbove, PlayStation, Count };

struct PadPoint {
    float X = 0.0F, Y = 0.0F;
};

// The picture's size, and its parts from its centre, in dp. The right side
// mirrors the left one.
inline constexpr float kPadArtWidth = 470.0F, kPadArtHeight = 330.0F;
inline constexpr PadPoint kPadUpper{120.4F, -44.8F}, kPadLower{58.8F, 19.6F};
inline constexpr PadPoint kPadTrigger{120.0F, -145.0F}, kPadShoulder{166.0F, -116.0F}, kPadMenu{36.4F, -50.4F};
inline constexpr float kPadStick = 33.6F, kPadCross = 32.2F, kPadFace = 28.0F, kPadFaceRadius = 14.8F;

struct PadArt {
    std::uint16_t Width = 0, Height = 0;
    std::vector<std::uint8_t> Rgba8; // straight alpha
};

[[nodiscard]] std::string_view PadArtTextureName(PadShape shape) noexcept;
[[nodiscard]] std::optional<PadShape> PadShapeFromTextureName(std::string_view name) noexcept;
// Decoded once per shape; empty if the picture cannot be read.
[[nodiscard]] const PadArt& PadArtFor(PadShape shape);

namespace PadArtData {
extern const std::span<const std::uint8_t> kStickAbove, kCrossAbove; // PNG
}

} // namespace Oot3dNativeGame::Menu
