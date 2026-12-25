#pragma once

// Draws the in-game menu model as native UI primitives on the integrated UI
// canvas: the page tabs, the rows of the current page with the focused row's
// arrows, its help and the Resume button in one column at the left, straight
// over the game so that a change shows beside it. A row's list of values opens
// next to the column, a question over everything. The text comes from the
// baked menu fonts, the paper, the slots and the cursor from the painted parts
// (oot3d_menu_pages.h).

#include "oot3d_menu_model.h"
#include "oot3d_ui/ui_primitives.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Oot3dNativeGame::Menu {

// 1 dp is one pixel of a 1080-line window; the canvas is 240 units high.
inline constexpr float kDp = 240.0F / 1080.0F;

// `rgb` is 0xRRGGBB.
[[nodiscard]] constexpr oot3d::ui::UiColor MenuColor(std::uint32_t rgb, float alpha = 1.0F) noexcept {
    return {static_cast<float>((rgb >> 16U) & 0xFFU) / 255.0F, static_cast<float>((rgb >> 8U) & 0xFFU) / 255.0F,
            static_cast<float>(rgb & 0xFFU) / 255.0F, alpha};
}

struct Palette {
    oot3d::ui::UiColor Text = MenuColor(0xF7F0DF);
    oot3d::ui::UiColor Help = MenuColor(0xE8E0CC);
    oot3d::ui::UiColor Disabled = MenuColor(0x978C7C);
    oot3d::ui::UiColor Heading = MenuColor(0xE2C48C);
    oot3d::ui::UiColor Chosen = MenuColor(0xF2C55C); // the gold of what is worn
    oot3d::ui::UiColor Error = MenuColor(0xFF9078);
    oot3d::ui::UiColor Success = MenuColor(0xA6E68C);
    oot3d::ui::UiColor Outline = MenuColor(0x140C06);
    oot3d::ui::UiColor Slot = MenuColor(0x1A120C);
    oot3d::ui::UiColor SlotLine = MenuColor(0x8E6C48, 0.85F);
    oot3d::ui::UiColor Shade = MenuColor(0x0A0603, 0.66F);
    oot3d::ui::UiColor Backdrop = MenuColor(0x0A0603, 0.60F);
};

// How far the menu's movement has come. The host keeps one and sets `Seconds`
// before each frame; without one everything stands where it belongs.
struct MenuMotion {
    bool Instant = true;
    float Seconds = 0.0F;
    float Shown = 0.0F, Turned = 1.0F, List = 0.0F, Question = 0.0F; // 0 to 1
    std::size_t Tab = 0;
    float From = 1.0F; // the side a new page comes from
    bool ListFresh = true;
    // Places on the canvas; below any of them before the first frame.
    float TabX = -1.0F, TabWidth = -1.0F, CursorY = -1.0F, ListY = -1.0F;

    [[nodiscard]] float Toward(float value, float time) const noexcept { return Instant ? 1.0F : std::min(1.0F, value + Seconds / time); }
    void Glide(float& value, float target, bool jump = false) const noexcept;
};

// The footer's persistent action that closes the menu and resumes the game.
inline constexpr const char* kResumeLabel = "Resume";

// The controls the footer names, as text that may carry button prompts
// (HintsFor in oot3d_menu_prompts.h gives them for the device in use). An
// empty one is left out (Back and the tabs on touch, where a tap does it).
struct Hints {
    std::string Confirm = "A";
    std::string Back = "B";
    std::string TabPrevious = "LB";
    std::string TabNext = "RB";
    std::string Change = "\xE2\x80\xB9 \xE2\x80\xBA"; // ‹ ›
    // The keys that close the menu, beside the Resume button's label.
    std::string Close = "Esc / R3";
};

// How large the menu is drawn. `Dp` is canvas units per dp: kDp keeps the
// proportions of a 1080-line window (a desktop monitor); a small screen held
// close draws every dp larger. `Touch` sizes the targets for a finger.
struct Metrics {
    float Dp = kDp;
    bool Touch = false;
};

// The dp scale for a presentation picture `heightMillimetres` tall, from the
// display's physical size: a dp stays about 0.15 mm, so a phone or a handheld
// gets a larger menu and a monitor or a laptop keeps kDp (scale 1). Unknown
// or implausible sizes keep 1.
[[nodiscard]] float MenuDensityScale(float heightMillimetres) noexcept;

// The canvas area the open menu's column covers: what the game's HUD draws
// there is left out.
[[nodiscard]] oot3d::ui::UiRect MenuColumn(float canvasWidth, float canvasHeight, const Metrics& metrics) noexcept;

// Appends the menu for one frame; tells the model how many rows are visible.
// Returns the number of primitives appended.
std::size_t AppendMenuPresentation(Model& model, float canvasWidth, float canvasHeight,
                                   std::vector<oot3d::ui::UiPrimitive>& output, const Palette& palette = {},
                                   const Hints& hints = {}, const Metrics& metrics = {}, MenuMotion* motion = nullptr);

} // namespace Oot3dNativeGame::Menu
