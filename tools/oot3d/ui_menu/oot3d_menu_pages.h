#pragma once

// The menus' painted pictures: the pages of the pause menus, their paper
// header, the gold slots, the cursors and the shared parts. All of it is
// painted by art/paint_menu_art.py; the places are in oot3d_menu_page_layout.h.

#include "oot3d_menu_page_layout.h"
#include "oot3d_n64_ui_renderer.h"

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string_view>

namespace Oot3dNativeGame::Menu {

inline constexpr std::string_view kPageItems = "triaevum/menu/page_items";
inline constexpr std::string_view kPageEquipment = "triaevum/menu/page_equipment";
inline constexpr std::string_view kPageCollection = "triaevum/menu/page_collection";
inline constexpr std::string_view kPageSystem = "triaevum/menu/page_system";
// Majora's Mask's; its system page is the same.
inline constexpr std::string_view kPageMajoraItems = "triaevum/menu/page_majora_items";
inline constexpr std::string_view kPageMajoraMasks = "triaevum/menu/page_majora_masks";
inline constexpr std::string_view kPageMajoraCollection = "triaevum/menu/page_majora_collection";
inline constexpr std::string_view kGoldSheet = "triaevum/menu/gold";
inline constexpr std::string_view kRingSheet = "triaevum/menu/rings";
inline constexpr std::string_view kHeaderPicture = "triaevum/menu/header";
// The boxes behind the game's messages, for the renderer.
inline constexpr std::string_view kPlateSheet = "triaevum/menu/plates";
// The boards of the file screen (oot3d_menu_file_screen.h).
inline constexpr std::string_view kFileSheet = "triaevum/menu/files";
inline constexpr std::string_view kPartSheet = "triaevum/menu/parts";

namespace PageData {
struct Picture {
    std::string_view Name;
    std::span<const unsigned char> Color;    // JPEG; none: a cursor's white and blue
    std::span<const unsigned char> Coverage; // grey PNG; none: opaque
};
inline constexpr std::size_t kPictures = 13;
extern const std::array<Picture, kPictures> kAll;
} // namespace PageData

[[nodiscard]] std::optional<std::size_t> PageIndex(std::string_view name) noexcept;
// Starts decoding the pictures the menus show on other threads, once, so that a
// page opens without a hitch. Of the pages only those of the game that runs.
void PreparePages(bool majora = false);
// The decoded picture; later calls decode it again. False if it cannot be read.
bool TakePage(std::size_t index, oot3d::ui::UiTexturePixels& pixels);

} // namespace Oot3dNativeGame::Menu
