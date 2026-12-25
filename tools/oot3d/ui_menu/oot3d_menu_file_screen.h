#pragma once

// The game's file screen in the menus' style: the boards and buttons on its
// sheet and the corners of its cursor are painted over where the sheets are
// loaded. The hearts, numbers and medallions stay the game's.

#include <cstdint>
#include <span>
#include <string>

namespace Oot3dNativeGame::Menu {

// `rgba8` is one of the game's sheets at `scale` times its native size.
[[nodiscard]] bool IsFileScreenSheet(std::span<const std::uint8_t> rgba8, std::uint32_t width, std::uint32_t height,
                                     std::uint32_t scale) noexcept;
// Reads the painted boards on another thread, small, so that they are there from
// the first frame of the file screen, before the large ones are loaded.
void PrepareFileScreen();
// `languageFolder` is the game's menu folder, such as "04_EU_FRENCH": the words
// of the buttons are the ones it has there. Buttons in a language without
// words here stay as they are.
bool PaintFileScreenSheet(std::span<std::uint8_t> rgba8, std::uint32_t width, std::uint32_t height, std::uint32_t scale,
                          const std::string& languageFolder);

} // namespace Oot3dNativeGame::Menu
