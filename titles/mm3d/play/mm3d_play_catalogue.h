#pragma once

// What stands on the play screens in Majora's Mask 3D: its items, the masks
// each of Link's forms can wear, its songs and keepsakes. No guest memory.

#include "oot3d_play_ui.h"

#include <array>
#include <cstdint>

namespace Oot3dNativeGame::Mm3dPlay {

enum class Form : std::uint8_t { FierceDeity, Goron, Zora, Deku, Human };

// The save's places count on: 24 items, 24 masks, 7 bottles.
inline constexpr std::uint8_t kFirstMaskSlot = 24U, kFirstBottleSlot = 48U;
inline constexpr std::size_t kBottles = 7U, kFairyKinds = 5U;

struct State : Play::Snapshot {
  Form Link = Form::Human;
  std::array<std::uint8_t, kBottles> Bottles{};
  std::uint8_t Sword = 0U, Shield = 0U;                // levels from 1
  std::array<std::uint8_t, kFairyKinds> StrayFairies{}; // Clock Town, then the four temples
  // What the place forbids, and the place itself.
  bool NoItems = false, NoMasks = false, NoBottles = false;
  std::uint16_t Scene = 0U;
  std::uint16_t SwampSkulltulas = 0U, OceanSkulltulas = 0U;
};

// The mask of a transformation, or none for Link himself.
[[nodiscard]] std::uint8_t MaskOfForm(Form form) noexcept;
// The item of a worn mask by the game's own mask number (1..20).
[[nodiscard]] std::uint8_t MaskOfNumber(std::uint8_t number) noexcept;
[[nodiscard]] const Play::Catalogue &Catalogue() noexcept;

} // namespace Oot3dNativeGame::Mm3dPlay
