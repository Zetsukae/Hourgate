#pragma once

// The pieces the in-game menu and the play screens (ui_play) are drawn with:
// flat and textured quads, painted paper, slots and the cursor.

#include "oot3d_menu_art.h"
#include "oot3d_menu_font.h"
#include "oot3d_menu_pages.h"
#include "oot3d_menu_presentation.h"
#include "oot3d_ui/ui_contract_types.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace Oot3dNativeGame::Menu::Draw {

using oot3d::ui::UiColor;
using oot3d::ui::UiPrimitive;
using oot3d::ui::UiRect;

inline UiColor WithAlpha(UiColor color, float alpha) noexcept {
    color.alpha *= alpha;
    return color;
}

inline void Quad(std::vector<UiPrimitive>& output, const UiRect& rect, const UiColor& color, std::uint32_t layer) {
    if (rect.width <= 0.0F || rect.height <= 0.0F || color.alpha <= 0.0F) return;
    UiPrimitive primitive;
    primitive.subsystem = oot3d::ui::UiSubsystem::GameplayHud;
    primitive.role = oot3d::ui::UiPrimitiveRole::PauseBackground;
    primitive.destination = rect;
    primitive.color = color;
    primitive.layer = layer;
    output.push_back(std::move(primitive));
}

// A piece of a sheet of `sheetWidth` x `sheetHeight` texels.
inline void Sheet(std::vector<UiPrimitive>& output, std::string_view sheet, float sheetWidth, float sheetHeight, const MenuArtCell& cell,
                  const UiRect& rect, std::uint32_t layer, const UiColor& color = {1.0F, 1.0F, 1.0F, 1.0F}) {
    if (rect.width <= 0.0F || rect.height <= 0.0F || color.alpha <= 0.0F) return;
    UiPrimitive primitive;
    primitive.subsystem = oot3d::ui::UiSubsystem::GameplayHud;
    primitive.role = oot3d::ui::UiPrimitiveRole::PauseBackground;
    primitive.texture.semantic_name = std::string(sheet);
    primitive.destination = rect;
    primitive.uv = {cell.X / sheetWidth, cell.Y / sheetHeight, cell.Width / sheetWidth, cell.Height / sheetHeight};
    primitive.color = color;
    primitive.layer = layer;
    output.push_back(std::move(primitive));
}

inline void Art(std::vector<UiPrimitive>& output, const MenuArtCell& cell, const UiRect& rect, std::uint32_t layer,
                const UiColor& color = {1.0F, 1.0F, 1.0F, 1.0F}) {
    Sheet(output, kMenuArtTexture, kMenuArtWidth, kMenuArtHeight, cell, rect, layer, color);
}

// One of the painted parts.
inline void Part(std::vector<UiPrimitive>& output, const MenuArtCell& cell, const UiRect& rect, std::uint32_t layer,
                 const UiColor& color = {1.0F, 1.0F, 1.0F, 1.0F}) {
    Sheet(output, kPartSheet, kPartSheetWidth, kPartSheetHeight, cell, rect, layer, color);
}

// A part at any width: its ends keep their shape and the middle is cut, not
// squeezed. `scale` is canvas units per texel.
template <typename Draw>
void Stretch(const Draw& draw, const MenuArtCell& cell, float cap, const UiRect& rect, float scale) {
    const float end = std::min(cap * scale, rect.width * 0.5F);
    const float middle = rect.width - 2.0F * end;
    const float source = std::min(middle / scale, cell.Width - 2.0F * cap);
    draw(MenuArtCell{cell.X, cell.Y, cap, cell.Height}, UiRect{rect.x, rect.y, end, rect.height});
    draw(MenuArtCell{cell.X + cap, cell.Y, source, cell.Height}, UiRect{rect.x + end, rect.y, middle, rect.height});
    draw(MenuArtCell{cell.X + cell.Width - cap, cell.Y, cap, cell.Height}, UiRect{rect.x + rect.width - end, rect.y, end, rect.height});
}

// A part at any size: its corners keep their shape.
inline void Nine(std::vector<UiPrimitive>& output, const MenuArtCell& cell, float cap, const UiRect& rect, float scale,
                 std::uint32_t layer, const UiColor& color = {1.0F, 1.0F, 1.0F, 1.0F}) {
    const auto draw = [&](const MenuArtCell& piece, const UiRect& at) { Part(output, piece, at, layer, color); };
    const float end = std::min(cap * scale, rect.height * 0.5F), middle = rect.height - 2.0F * end;
    Stretch(draw, {cell.X, cell.Y, cell.Width, cap}, cap, {rect.x, rect.y, rect.width, end}, scale);
    Stretch(draw, {cell.X, cell.Y + cap, cell.Width, std::min(middle / scale, cell.Height - 2.0F * cap)}, cap,
            {rect.x, rect.y + end, rect.width, middle}, scale);
    Stretch(draw, {cell.X, cell.Y + cell.Height - cap, cell.Width, cap}, cap, {rect.x, rect.y + rect.height - end, rect.width, end}, scale);
}

// A dark see-through panel with cut corners and the fine line inside it.
inline void Slot(std::vector<UiPrimitive>& output, const UiRect& rect, float dp, const Palette& palette, float alpha,
          std::uint32_t layer) {
    const float corner = std::min(kSlotCorner / kMenuArtTexelsPerDp * dp, rect.height * 0.5F);
    const auto draw = [&](const MenuArtCell& cell, const UiColor& color, bool filled) {
        const auto piece = [&](const MenuArtCell& part, const UiRect& at) { Art(output, part, at, layer, color); };
        const MenuArtCell top{cell.X, cell.Y, cell.Width, kSlotCorner};
        const MenuArtCell bottom{cell.X, cell.Y + cell.Height - kSlotCorner, cell.Width, kSlotCorner};
        const float scale = corner / kSlotCorner;
        Stretch(piece, top, kSlotCorner, {rect.x, rect.y, rect.width, corner}, scale);
        Stretch(piece, bottom, kSlotCorner, {rect.x, rect.y + rect.height - corner, rect.width, corner}, scale);
        const float middle = rect.height - 2.0F * corner;
        if (filled) {
            Quad(output, {rect.x, rect.y + corner, rect.width, middle}, color, layer);
            return;
        }
        const MenuArtCell left{cell.X, cell.Y + kSlotCorner, kSlotCorner, 8.0F};
        const MenuArtCell right{cell.X + cell.Width - kSlotCorner, cell.Y + kSlotCorner, kSlotCorner, 8.0F};
        Art(output, left, {rect.x, rect.y + corner, corner, middle}, layer, color);
        Art(output, right, {rect.x + rect.width - corner, rect.y + corner, corner, middle}, layer, color);
    };
    draw(kSlotCell, WithAlpha(palette.Slot, alpha), true);
    draw(kSlotLineCell, palette.SlotLine, false);
}

// The glowing white frame around what the keys or the pad act on. `scale`
// makes it finer than round the pause menu's slots.
inline void Cursor(std::vector<UiPrimitive>& output, const UiRect& rect, float dp, std::uint32_t layer, float alpha = 1.0F, float scale = 1.0F) {
    const float texel = dp * scale / kPageTexelsPerDp, out = kRingMargin * texel;
    Nine(output, kPartSquareRing, kRingMargin + 24.0F, {rect.x - out, rect.y - out, rect.width + 2.0F * out, rect.height + 2.0F * out}, texel,
         layer, {1.0F, 1.0F, 1.0F, alpha});
}

// A square slot of any size with a painted rim.
inline void SquareSlot(std::vector<UiPrimitive>& output, const UiRect& rect, float dp, bool gold, std::uint32_t layer, float alpha = 1.0F) {
    const float texel = dp / kPageTexelsPerDp, out = 8.0F * texel;
    Nine(output, gold ? kPartSquareGold : kPartSquare, 40.0F, {rect.x - out, rect.y - out, rect.width + 2.0F * out, rect.height + 2.0F * out},
         texel, layer, {1.0F, 1.0F, 1.0F, alpha});
}

// A fine line that rolls up at both ends, `half` to each side of `x`.
inline void Rule(std::vector<UiPrimitive>& output, float x, float y, float half, float dp, std::uint32_t layer) {
    const float texel = dp / kPageTexelsPerDp, width = kPartRuleEnd.Width * texel, height = kPartRuleEnd.Height * texel;
    // The curl hangs below the line, which is 12 texels down its cell.
    const float top = y - 12.0F * texel, thick = 3.0F * texel;
    Part(output, kPartRuleEnd, {x - half - width, top, width, height}, layer);
    const MenuArtCell mirrored{kPartRuleEnd.X + kPartRuleEnd.Width, kPartRuleEnd.Y, -kPartRuleEnd.Width, kPartRuleEnd.Height};
    Part(output, mirrored, {x + half, top, width, height}, layer);
    Quad(output, {x - half - texel, y - thick * 0.5F, 2.0F * (half + texel), thick}, MenuColor(0x9E8A6C), layer);
}

// Baseline that centres a line of `size` text in a box from y to y + height:
// the visual centre of mixed-case text sits near 0.36 em above the baseline.
inline float CenteredBaseline(float size, float y, float height) noexcept { return y + height * 0.5F + size * 0.36F; }

inline TextStyle Lettering(float size, const UiColor& color, const Palette& palette, TextAlign align, std::uint32_t layer,
                    FontStyle font = FontStyle::Heading) {
    TextStyle style{font, size, color, align, false, layer};
    style.Outline = WithAlpha(palette.Outline, color.alpha);
    return style;
}

// A pointed button, its label in the middle; gold and framed when chosen.
inline void Button(std::vector<UiPrimitive>& output, const UiRect& rect, const std::string& label, float size, const Palette& palette,
                   bool chosen, std::uint32_t panel, std::uint32_t text, std::uint32_t cursor) {
    constexpr float kTall = 104.0F, kPoint = 60.0F; // texels of its body and of a pointed end
    const float texel = rect.height / kTall;
    const auto grown = [&](const MenuArtCell& cell) {
        const float out = (cell.Height - kTall) * 0.5F * texel;
        return UiRect{rect.x - out, rect.y - out, rect.width + 2.0F * out, rect.height + 2.0F * out};
    };
    const auto draw = [&](const MenuArtCell& cell, float cap, std::uint32_t layer) {
        Stretch([&](const MenuArtCell& piece, const UiRect& at) { Part(output, piece, at, layer); }, cell, cap, grown(cell), texel);
    };
    draw(chosen ? kPartPlaqueGold : kPartPlaque, kPoint, panel);
    if (chosen) draw(kPartPlaqueRing, kPoint + kRingMargin, cursor);
    AppendText(output, Lettering(size, palette.Text, palette, TextAlign::Center, text), rect.x + rect.width * 0.5F,
               CenteredBaseline(size, rect.y, rect.height), label);
}

} // namespace Oot3dNativeGame::Menu::Draw
