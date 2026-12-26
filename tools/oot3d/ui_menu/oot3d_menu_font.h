#pragma once

// Text for the in-game menu as native UI primitives: one textured quad per
// glyph from the baked Alegreya Sans atlases (oot3d_menu_font_atlas_data),
// drawn by the integrated UI renderer like the HUD. The atlases reach the
// renderer through a texture provider that answers the menu's own texture
// names and hands every other name on. Text may carry button prompts
// (oot3d_menu_glyphs.h): they are measured, wrapped, elided and drawn with
// the letters, from the button glyph atlas (oot3d_menu_button_glyphs.h).

#include "oot3d_menu_art.h"
#include "oot3d_menu_font_atlas_data.h"
#include "oot3d_n64_ui_renderer.h"
#include "oot3d_ui/ui_primitives.h"

#include <cstdint>
#include <functional>
#include <future>
#include <map>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Oot3dNativeGame::Menu {

enum class FontStyle : std::uint8_t { Body, Heading };

inline constexpr std::string_view kBodyFontTexture = "triaevum/menu/font/body";
inline constexpr std::string_view kHeadingFontTexture = "triaevum/menu/font/heading";
// The same letters grown by a border, drawn behind them.
inline constexpr std::string_view kBodyOutlineTexture = "triaevum/menu/font/body_outline";
inline constexpr std::string_view kHeadingOutlineTexture = "triaevum/menu/font/heading_outline";

enum class TextAlign : std::uint8_t { Left, Center, Right };

struct TextStyle {
    FontStyle Font = FontStyle::Body;
    float Size = 4.0F; // glyph pixel size in canvas units
    oot3d::ui::UiColor Color{};
    TextAlign Align = TextAlign::Left;
    bool Uppercase = false;
    std::uint32_t Layer = 0;
    // A border around the letters, as the game's own lettering has; clear: none.
    oot3d::ui::UiColor Outline{0.0F, 0.0F, 0.0F, 0.0F};
};

// Canvas-unit metrics of a style: the line box is Ascent + Descent high.
struct FontMetrics {
    float Ascent = 0.0F;
    float Descent = 0.0F;
    [[nodiscard]] float LineHeight() const noexcept { return Ascent + Descent; }
};

[[nodiscard]] FontMetrics MeasureFont(FontStyle font, float size) noexcept;
// Advance width of the text (UTF-8) in canvas units; unknown glyphs take the
// width of '?'.
[[nodiscard]] float MeasureText(FontStyle font, float size, std::string_view utf8, bool uppercase = false);
[[nodiscard]] std::vector<std::uint32_t> DecodeUtf8(std::string_view utf8);
[[nodiscard]] std::string UppercaseUtf8(std::string_view utf8);

// Appends the glyph quads of one line. `x` is the pen origin of the alignment
// (left edge, centre or right edge) and `baselineY` the baseline, in canvas
// units. Returns the advance width drawn.
float AppendText(std::vector<oot3d::ui::UiPrimitive>& output, const TextStyle& style, float x, float baselineY,
                 std::string_view utf8);
// Greedy word wrap to `maxWidth` canvas units.
[[nodiscard]] std::vector<std::string> WrapText(FontStyle font, float size, std::string_view utf8, float maxWidth);
// Text cut with an ellipsis when wider than `maxWidth`.
[[nodiscard]] std::string ElideText(FontStyle font, float size, std::string_view utf8, float maxWidth,
                                    bool uppercase = false);

// One outlined letter centred on `centre` in a cell of `width` x `height` pixels: `ink`
// takes the light of each pixel (255 in the letter, `borderInk` in its border)
// and `coverage` its opacity. False when the font has no such letter.
bool PaintLetter(FontStyle font, std::uint32_t codepoint, float size, float centre, float baseline, float border,
                 std::uint8_t borderInk, std::uint32_t width, std::uint32_t height, std::span<std::uint8_t> ink,
                 std::span<std::uint8_t> coverage);

// Draws one letter's coverage at any size, sharp: from the pen at `left` in
// `size` and `width` times as wide as the font has it. False when the font has
// no such letter. All in pixels of the cell.
bool PaintLetterCoverage(FontStyle font, std::uint32_t codepoint, float size, float left, float stretch, float baseline,
                         std::uint32_t width, std::uint32_t height, std::span<std::uint8_t> coverage);
// How far a letter moves the pen in size 1; 0 for one the font lacks.
[[nodiscard]] float LetterAdvance(FontStyle font, std::uint32_t codepoint) noexcept;

// Resolves the menu font atlases and the menu art (each decoded once) and defers every other
// identity to the provider the renderer had.
class MenuFontTextureProvider final : public oot3d::ui::UiTextureProvider {
  public:
    explicit MenuFontTextureProvider(const oot3d::ui::UiTextureProvider* next) noexcept : mNext(next) {}
    bool Resolve(const oot3d::ui::UiTextureIdentity& identity, oot3d::ui::UiTexturePixels& pixels,
                 std::string* error) const override;
    std::uint64_t Revision() const noexcept override { return mNext != nullptr ? mNext->Revision() : 0U; }
    [[nodiscard]] static bool IsMenuTexture(std::string_view semanticName) noexcept;
    // Where the menu art's pictures come from; without it plain shapes stand
    // in. Called again until its result is not provisional.
    void SetArtSource(std::function<MenuArtSources()> source) { mArtSource = std::move(source); }
    // A picture that others make, for every frame or once, by its name.
    void SetLiveSource(std::string name, std::function<bool(oot3d::ui::UiTexturePixels&)> source) {
        mLive[std::move(name)] = std::move(source);
    }
    // Once per presented frame: composes the art on another thread as soon as
    // its pictures are loaded, and again after the texture pack changed.
    void UpdateArt();
    void ShowMajoraPages() { mMajoraPages = true; }

  private:
    const oot3d::ui::UiTextureProvider* mNext = nullptr;
    mutable std::mutex mMutex;
    std::function<MenuArtSources()> mArtSource;
    std::map<std::string, std::function<bool(oot3d::ui::UiTexturePixels&)>, std::less<>> mLive;
    mutable oot3d::ui::UiTexturePixels mBody, mHeading, mBodyOutline, mHeadingOutline, mArt;
    std::future<MenuArtImage> mComposing;
    std::uint64_t mComposingRevision = 0;
    std::uint64_t mArtRevision = 0;
    bool mMajoraPages = false;
    bool mArtFinal = false;
    std::uint32_t mArtWait = 0;
};

} // namespace Oot3dNativeGame::Menu
