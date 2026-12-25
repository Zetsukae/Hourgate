#pragma once

#include "oot3d_native_pica_submission.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

namespace Oot3dNativeGame {

// Text in the game's small system font (rom:/message/sys8.qbf, 8x16 letters
// with their black border baked in): the date and time of a saved game. The
// letters are five pixels wide, so enlarging them cannot make them sharp. Each
// cell of such a sheet is matched, byte for byte, with the font's own letter
// and drawn again from the menu's outlined font. Cells that match no letter
// keep their pixels.
class SystemFontRedraw {
  public:
    static constexpr std::uint32_t kCellWidth = 8U, kCellHeight = 16U;
    static constexpr std::uint32_t kDensity = 6U;

    // Paints a letter into a cell, `centre` pixels from its left edge (where
    // the font's own letter has its middle): `ink` and `coverage` hold width * height
    // values of 0..255. False when the font has no such letter.
    using Painter = std::function<bool(char32_t code, float centre, std::uint32_t width, std::uint32_t height,
                                       std::span<std::uint8_t> ink, std::span<std::uint8_t> coverage)>;

    bool Load(std::span<const std::uint8_t> qbf, Painter painter, std::string* error);
    [[nodiscard]] bool Loaded() const noexcept { return !mLetters.empty(); }
    void Resolve(const Oot3dPicaTextureState& texture, Oot3dPicaResourceSnapshot& resource);
    std::uint64_t Rebuilds = 0, Replacements = 0;

  private:
    struct Character {
        char32_t Code = 0;
        float Centre = 0.0F; // native pixels
    };
    struct Sheet {
        std::vector<std::uint8_t> Native;
        std::shared_ptr<const std::vector<std::uint8_t>> Encoded; // null: not this font
        std::uint64_t Hash = 0;
    };
    const Sheet& Redraw(std::span<const std::uint8_t> native, std::uint32_t width, std::uint32_t height);
    // The HD cell (LA4, row by row) of a letter; empty when it cannot be drawn.
    const std::vector<std::uint8_t>& Letter(const Character& character);

    Painter mPainter;
    std::unordered_map<std::string, Character> mLetters; // by native cell
    std::unordered_map<char32_t, std::vector<std::uint8_t>> mDrawn;
    std::vector<Sheet> mSheets; // most recent last
};

} // namespace Oot3dNativeGame
