#pragma once

// The pictures the in-game menu's art is cut from: the game's own pause and
// file screen textures, read from the installed game and replaced by the
// texture pack's versions as the running game's are.

#include "oot3d_menu_art.h"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace Oot3dNativeGame {

// `folders`: the language folders of rom:/menu, preferred first. Unreadable
// files leave the menu its plain shapes.
[[nodiscard]] std::function<Menu::MenuArtSources()>
MakeGameMenuArtSource(const std::filesystem::path &romfs, uint64_t offset,
                      uint64_t size, const std::vector<std::string> &folders);

} // namespace Oot3dNativeGame
