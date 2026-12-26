#pragma once

// The names and descriptions of items and masks from the game's message file
// (rom:/message/eu/eu?.gmsg, one language each).

#include "oot3d_play_ui.h"

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace Oot3dNativeGame::Mm3dPlay {

// The file of the console's language.
[[nodiscard]] std::string MessageFile(std::uint8_t systemLanguage);

class Texts {
public:
  void Load(std::vector<std::uint8_t> file);
  // `button` names what does now what the console's button of that code did.
  using ButtonNames = std::function<std::string(unsigned)>;
  [[nodiscard]] Play::ItemText Item(std::uint8_t item, const ButtonNames &button) const;
  [[nodiscard]] std::string Song(std::uint8_t song) const;

private:
  [[nodiscard]] Play::ItemText Message(std::uint16_t message, const ButtonNames &button) const;
  struct Place {
    std::uint32_t Offset = 0U, Size = 0U;
  };
  std::vector<std::uint8_t> mFile;
  std::unordered_map<std::uint16_t, Place> mMessages;
};

} // namespace Oot3dNativeGame::Mm3dPlay
