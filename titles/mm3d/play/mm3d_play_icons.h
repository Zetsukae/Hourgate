#pragma once

// Pictures of Majora's items for the play screens. The game's own are 42
// pixels large; these are drawn once from its item models, and from the small
// pictures where it has no model. Everything comes from the player's game.

#include "oot3d_item_model.h"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Oot3dNativeGame::Mm3dPlay {

// Reads a file of the game: folder and name.
using GameFileReader = std::function<std::vector<std::uint8_t>(const std::string &, const std::string &)>;

inline constexpr std::string_view kIconSheet = "triaevum/play/mm3d_items";
inline constexpr std::uint32_t kIconSize = 192U, kIconColumns = 11U, kIconRows = 12U;
// The game's item numbers, then the stray fairies of the four temples, which
// the game tells apart by their colour alone.
inline constexpr std::uint8_t kTempleFairies = 0x79U;
inline constexpr std::size_t kIcons = kTempleFairies + 4U;

struct IconSheet {
  std::uint32_t Width = 0U, Height = 0U;
  std::vector<std::uint8_t> Rgba8;
};

// Where an item stands on the sheet, in texture coordinates.
[[nodiscard]] std::optional<std::array<float, 4>> IconPlace(std::uint8_t item) noexcept;
// The place of an item on the game's own sheet, in pixels; none for the
// songs and what has no picture.
[[nodiscard]] std::optional<std::array<int, 2>> NativeIconPlace(std::uint8_t item) noexcept;

// The models of an item, ready to be drawn; empty without one.
struct ItemModels {
  std::vector<Play::ItemModel> Models;
  float Turn = 0.0F;
};
[[nodiscard]] ItemModels ReadItemModels(std::uint8_t item, const GameFileReader &read);

// Takes about a second; for another thread. What cannot be read stays empty.
[[nodiscard]] IconSheet DrawIconSheet(const GameFileReader &read);

} // namespace Oot3dNativeGame::Mm3dPlay
