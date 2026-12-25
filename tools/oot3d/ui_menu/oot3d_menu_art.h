#pragma once

// The coverage shapes the menus are drawn with (a panel with cut corners, the
// fine line in it, a shade) and the red clef of the game's ocarina page, cut
// at run time from the player's own copy. The painted pictures are in
// oot3d_menu_pages.h.

#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

namespace Oot3dNativeGame::Menu {

inline constexpr std::string_view kMenuArtTexture = "triaevum/menu/art";

struct MenuArtImage {
    std::uint32_t Width = 0;
    std::uint32_t Height = 0;
    std::vector<std::uint8_t> Rgba8;
};

// One of the game's pictures, shared with whoever loaded it.
struct MenuArtPicture {
    std::uint32_t Width = 0;
    std::uint32_t Height = 0;
    std::shared_ptr<const std::vector<std::uint8_t>> Rgba8;
};

// The game's pictures at any resolution (a texture pack's may be larger).
struct MenuArtSources {
    std::optional<MenuArtPicture> OcarinaPage; // menu_okarina_parts00
    // Larger pictures are still loading: ask again.
    bool Provisional = false;
};

struct MenuArtCell {
    float X, Y, Width, Height;
};

inline constexpr std::uint32_t kMenuArtWidth = 1024;
inline constexpr std::uint32_t kMenuArtHeight = 768;
// The cells hold two texels per dp.
inline constexpr float kMenuArtTexelsPerDp = 2.0F;
inline constexpr MenuArtCell kSlotCell{500, 4, 96, 96};     // coverage: a panel with cut corners
inline constexpr MenuArtCell kSlotLineCell{604, 4, 96, 96}; // coverage: the fine line inside it
inline constexpr float kSlotCorner = 28.0F;
inline constexpr MenuArtCell kShadeCell{4, 312, 512, 8}; // coverage: fades out to the right
inline constexpr MenuArtCell kClefCell{4, 340, 200, 384}; // the red clef, without the box it lies on

[[nodiscard]] MenuArtImage ComposeMenuArt(const MenuArtSources& sources);

} // namespace Oot3dNativeGame::Menu
