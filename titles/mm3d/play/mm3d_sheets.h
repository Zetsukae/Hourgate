#pragma once

// The picture sheets of Majora's Mask 3D's screens: found in the player's own
// game, so that the renderer knows them when they are drawn and enlarges them.

#include "triaevum_title_play.h"

#include <cstdint>
#include <functional>
#include <span>
#include <string_view>
#include <vector>

namespace Oot3dNativeGame::Mm3dPlay {

// The picture of a ctxb file: its size and the encoded bytes of its first level.
struct SheetFile {
  std::uint32_t Width = 0U, Height = 0U;
  std::uint8_t Format = 0U; // as the renderer counts them
  std::span<const std::uint8_t> Pixels;
};
[[nodiscard]] SheetFile ReadSheetFile(std::span<const std::uint8_t> ctxb);

// The box behind messages has four plates, each a quarter of the sheet: talk,
// a wooden sign, a plain box and the ocarina's lines. `painted` is the other
// game's painted sheet; its boxes become violet, the lines come from `native`.
void PaintPlates(std::span<const std::uint8_t> native, std::span<std::uint8_t> painted, std::uint32_t scale);

// Tells the renderer about the sheets; they are read in the background.
void UseSharpSheets(TitlePlayUi::FileReader read, std::uint8_t systemLanguage, std::function<std::vector<std::uint8_t>()> plates);

} // namespace Oot3dNativeGame::Mm3dPlay
