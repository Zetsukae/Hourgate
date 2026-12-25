#pragma once

#include <cstdint>
#include <functional>
#include <span>
#include <vector>

namespace Oot3d::Renderer {

// The area maps of the HUD are small flat drawings (128x128, stretched about
// five times on a 1440p screen): an outline in one light ink over a flat fill,
// with a black border and one uniform transparency. They are recognised by
// that structure, not by a list of hashes, and redrawn at a higher resolution
// from the game's own pixels when they are loaded. No picture is shipped.
inline constexpr uint32_t kMapRedrawScale = 8U;

// Whether a decoded RGBA8 picture has the structure of an area map.
[[nodiscard]] bool LooksLikeAreaMap(std::span<const uint8_t> rgba8,
                                    uint32_t width, uint32_t height) noexcept;

// The same map, kMapRedrawScale times larger, with smooth edges. Empty when
// the picture is not an area map.
[[nodiscard]] std::vector<uint8_t> RedrawAreaMap(
    std::span<const uint8_t> rgba8, uint32_t width, uint32_t height);

// A dungeon's room on the HUD: a flat floor inside one light wall line, with a
// soft glow around it on a see-through black box.
[[nodiscard]] bool LooksLikeRoomMap(std::span<const uint8_t> rgba8,
                                    uint32_t width, uint32_t height) noexcept;
[[nodiscard]] std::vector<uint8_t> RedrawRoomMap(
    std::span<const uint8_t> rgba8, uint32_t width, uint32_t height);

// Either kind.
[[nodiscard]] bool LooksLikeMap(std::span<const uint8_t> rgba8,
                                uint32_t width, uint32_t height) noexcept;
[[nodiscard]] std::vector<uint8_t> RedrawMap(
    std::span<const uint8_t> rgba8, uint32_t width, uint32_t height);

// The boxes behind messages: one sheet of flat plates with hard, stepped rims.
[[nodiscard]] bool LooksLikePlates(std::span<const uint8_t> rgba8,
                                   uint32_t width, uint32_t height) noexcept;
[[nodiscard]] std::vector<uint8_t> RedrawPlates(
    std::span<const uint8_t> rgba8, uint32_t width, uint32_t height);

// A painted sheet of the same four plates, kMapRedrawScale times the native
// size, to use in place of the enlarged one; the staff's lines and clef are
// still drawn from the game's picture. Set before the first texture loads.
void SetPaintedPlates(std::function<std::vector<uint8_t>()> source);

// The sheet with the arrows that tell a message goes on or ends, beside the
// button pictures. PaintArrows draws those gold in place, on a picture `scale`
// times the native size; false when it is another picture.
[[nodiscard]] bool LooksLikeMessageParts(std::span<const uint8_t> rgba8,
                                         uint32_t width, uint32_t height, uint32_t scale) noexcept;
bool PaintArrows(std::span<uint8_t> rgba8, uint32_t width, uint32_t height, uint32_t scale);

// More sheets the program paints over in place. `Recognises` runs for every new
// texture and has to be quick; `Paint` runs on the loader's threads. Both get
// a picture `scale` times its native size. Set before the first texture loads.
struct SheetPainter {
    std::function<bool(std::span<const uint8_t> rgba8, uint32_t width, uint32_t height, uint32_t scale)> Recognises;
    std::function<void(std::span<uint8_t> rgba8, uint32_t width, uint32_t height, uint32_t scale)> Paint;
};
void SetSheetPainter(SheetPainter painter);
// Everything that is painted over: the arrows and the program's sheets.
void PaintSheets(std::span<uint8_t> rgba8, uint32_t width, uint32_t height, uint32_t scale);

// The names of places and bosses: one line or two of light grey letters with a
// black outline on nothing.
[[nodiscard]] bool LooksLikeLettering(std::span<const uint8_t> rgba8,
                                      uint32_t width, uint32_t height) noexcept;
[[nodiscard]] std::vector<uint8_t> RedrawLettering(
    std::span<const uint8_t> rgba8, uint32_t width, uint32_t height);

// Any of the pictures above.
[[nodiscard]] bool LooksRedrawable(std::span<const uint8_t> rgba8,
                                   uint32_t width, uint32_t height) noexcept;
[[nodiscard]] std::vector<uint8_t> RedrawPicture(
    std::span<const uint8_t> rgba8, uint32_t width, uint32_t height);

// A texture pack's picture, `scale` times the native size: the see-through
// black frames in it often keep the native pixels' steps. Smooths their rims
// in place and leaves everything else alone. True when something changed.
bool SmoothDarkFrames(std::span<uint8_t> rgba8, uint32_t width, uint32_t height,
                      uint32_t scale);

} // namespace Oot3d::Renderer
