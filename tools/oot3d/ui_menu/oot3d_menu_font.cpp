#include "oot3d_menu_font.h"

#include "oot3d_menu_art.h"
#include "oot3d_menu_button_glyphs.h"
#include "oot3d_menu_pad_art.h"
#include "oot3d_menu_pages.h"
#include "oot3d_menu_glyphs.h"
#include "oot3d_ui/ui_contract_types.h"

#include <stb_image.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <limits>

namespace Oot3dNativeGame::Menu {
namespace {

const MenuFontData::MenuFontAtlasRecord& Atlas(FontStyle font) noexcept {
    return font == FontStyle::Heading ? MenuFontData::kHeadingAtlas : MenuFontData::kBodyAtlas;
}

const MenuFontData::MenuGlyphRecord* FindGlyph(const MenuFontData::MenuFontAtlasRecord& atlas,
                                               std::uint32_t codepoint) noexcept {
    // The glyph table is sorted by codepoint.
    const auto found = std::lower_bound(
        atlas.Glyphs.begin(), atlas.Glyphs.end(), codepoint,
        [](const MenuFontData::MenuGlyphRecord& glyph, std::uint32_t code) { return glyph.Codepoint < code; });
    if (found != atlas.Glyphs.end() && found->Codepoint == codepoint) return &*found;
    return nullptr;
}

const MenuFontData::MenuGlyphRecord* GlyphOrFallback(const MenuFontData::MenuFontAtlasRecord& atlas,
                                                     std::uint32_t codepoint) noexcept {
    if (const auto* glyph = FindGlyph(atlas, codepoint)) return glyph;
    return FindGlyph(atlas, static_cast<std::uint32_t>('?'));
}

std::uint32_t UppercaseCodepoint(std::uint32_t code) noexcept {
    if (code >= 'a' && code <= 'z') return code - 0x20U;
    if (code >= 0xE0U && code <= 0xFEU && code != 0xF7U) return code - 0x20U;
    return code;
}

void EncodeUtf8(std::uint32_t code, std::string& out) {
    if (code < 0x80U) {
        out.push_back(static_cast<char>(code));
    } else if (code < 0x800U) {
        out.push_back(static_cast<char>(0xC0U | (code >> 6U)));
        out.push_back(static_cast<char>(0x80U | (code & 0x3FU)));
    } else if (code < 0x10000U) {
        out.push_back(static_cast<char>(0xE0U | (code >> 12U)));
        out.push_back(static_cast<char>(0x80U | ((code >> 6U) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | (code & 0x3FU)));
    } else {
        out.push_back(static_cast<char>(0xF0U | (code >> 18U)));
        out.push_back(static_cast<char>(0x80U | ((code >> 12U) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | ((code >> 6U) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | (code & 0x3FU)));
    }
}

// The outline atlas: every glyph's cell grown by kOutline texels on each side.
constexpr int kOutline = 8;
constexpr int kOutlineAtlasWidth = 2048;

struct OutlineLayout {
    int Height = 0;
    std::vector<std::pair<int, int>> Cells; // by glyph index
};

const OutlineLayout& OutlineCells(FontStyle font) {
    const auto place = [](const MenuFontData::MenuFontAtlasRecord& atlas) {
        OutlineLayout layout;
        int x = 1, y = 1, rowHeight = 0;
        for (const auto& glyph : atlas.Glyphs) {
            const int width = glyph.Width + 2 * kOutline, height = glyph.Height + 2 * kOutline;
            if (x + width + 1 > kOutlineAtlasWidth) {
                x = 1;
                y += rowHeight + 1;
                rowHeight = 0;
            }
            layout.Cells.emplace_back(x, y);
            x += width + 1;
            rowHeight = std::max(rowHeight, height);
        }
        layout.Height = y + rowHeight + 1;
        return layout;
    };
    static const OutlineLayout body = place(Atlas(FontStyle::Body));
    static const OutlineLayout heading = place(Atlas(FontStyle::Heading));
    return font == FontStyle::Heading ? heading : body;
}

// Squared distances to the nearest sample along one line (Felzenszwalb).
void NearestSquared(std::vector<float>& line, std::vector<float>& out, std::vector<int>& at, std::vector<float>& from) {
    const int count = static_cast<int>(line.size());
    int last = 0;
    at[0] = 0;
    from[0] = -std::numeric_limits<float>::max();
    for (int q = 1; q < count; ++q) {
        const auto meet = [&](int p) {
            return (line[q] + static_cast<float>(q * q) - line[p] - static_cast<float>(p * p)) / static_cast<float>(2 * (q - p));
        };
        float start = meet(at[last]);
        while (last > 0 && start <= from[last]) start = meet(at[--last]);
        at[++last] = q;
        from[last] = start;
    }
    for (int q = 0, part = 0; q < count; ++q) {
        while (part < last && from[part + 1] < static_cast<float>(q)) ++part;
        const float offset = static_cast<float>(q - at[part]);
        out[q] = offset * offset + line[at[part]];
    }
    line.swap(out);
}

oot3d::ui::UiTexturePixels BuildOutline(FontStyle font, const oot3d::ui::UiTexturePixels& letters) {
    const auto& atlas = Atlas(font);
    const auto& layout = OutlineCells(font);
    oot3d::ui::UiTexturePixels result;
    result.width = kOutlineAtlasWidth;
    result.height = static_cast<std::uint16_t>(layout.Height);
    result.rgba8.assign(static_cast<std::size_t>(kOutlineAtlasWidth) * static_cast<std::size_t>(layout.Height) * 4U, 0xFFU);
    for (std::size_t alpha = 3; alpha < result.rgba8.size(); alpha += 4U) result.rgba8[alpha] = 0U;
    for (std::size_t index = 0; index < atlas.Glyphs.size(); ++index) {
        const auto& glyph = atlas.Glyphs[index];
        if (glyph.Width == 0U || glyph.Height == 0U) continue;
        const int width = glyph.Width + 2 * kOutline, height = glyph.Height + 2 * kOutline;
        std::vector<float> field(static_cast<std::size_t>(width * height), 1.0e6F);
        for (int y = 0; y < glyph.Height; ++y) {
            for (int x = 0; x < glyph.Width; ++x) {
                const auto coverage = letters.rgba8[(static_cast<std::size_t>(glyph.Y + y) * letters.width +
                                                     static_cast<std::size_t>(glyph.X + x)) * 4U + 3U];
                if (coverage >= 128U) field[static_cast<std::size_t>((y + kOutline) * width + x + kOutline)] = 0.0F;
            }
        }
        const auto longest = static_cast<std::size_t>(std::max(width, height));
        std::vector<int> at(longest);
        std::vector<float> from(longest);
        for (int x = 0; x < width; ++x) {
            std::vector<float> line(static_cast<std::size_t>(height)), out(line.size());
            for (int y = 0; y < height; ++y) line[static_cast<std::size_t>(y)] = field[static_cast<std::size_t>(y * width + x)];
            NearestSquared(line, out, at, from);
            for (int y = 0; y < height; ++y) field[static_cast<std::size_t>(y * width + x)] = line[static_cast<std::size_t>(y)];
        }
        const auto [left, top] = layout.Cells[index];
        for (int y = 0; y < height; ++y) {
            const auto row = field.begin() + y * width;
            std::vector<float> line(row, row + width), out(line.size());
            NearestSquared(line, out, at, from);
            for (int x = 0; x < width; ++x) {
                // Dark at the letter and gone at the cell's edge: a soft shade, no line.
                const float near = std::clamp(1.0F - std::sqrt(line[static_cast<std::size_t>(x)]) / (static_cast<float>(kOutline) - 0.5F), 0.0F, 1.0F);
                const float cover = 0.88F * near * (2.0F - near);
                result.rgba8[(static_cast<std::size_t>(top + y) * kOutlineAtlasWidth + static_cast<std::size_t>(left + x)) * 4U + 3U] =
                    static_cast<std::uint8_t>(std::lround(cover * 255.0F));
            }
        }
    }
    return result;
}

void StoreArt(oot3d::ui::UiTexturePixels& pixels, MenuArtImage art) {
    pixels.width = static_cast<std::uint16_t>(art.Width);
    pixels.height = static_cast<std::uint16_t>(art.Height);
    pixels.rgba8 = std::move(art.Rgba8);
}

// One unit of laid-out text: a letter of the font, a prompt icon, or a
// prompt frame with its label (the codepoints [First, End) of the line).
struct TextUnit {
    std::size_t First = 0;
    std::size_t End = 0;
    std::optional<GlyphIcon> Icon;
    std::optional<GlyphFrame> Frame;
};

std::vector<TextUnit> SplitUnits(const std::vector<std::uint32_t>& codes) {
    std::vector<TextUnit> units;
    for (std::size_t index = 0; index < codes.size();) {
        TextUnit unit;
        unit.First = index;
        if (const auto frame = GlyphFrameOpenFromCodepoint(codes[index])) {
            unit.Frame = frame;
            std::size_t end = index + 1;
            while (end < codes.size() && !IsGlyphFrameClose(codes[end])) ++end;
            unit.End = std::min(end + 1, codes.size());
        } else {
            unit.Icon = GlyphIconFromCodepoint(codes[index]);
            unit.End = index + 1;
        }
        index = unit.End;
        units.push_back(unit);
    }
    return units;
}

// A frame's label: the codepoints between its opening and closing ones.
std::vector<std::uint32_t> FrameLabel(const std::vector<std::uint32_t>& codes, const TextUnit& unit) {
    std::size_t end = unit.End;
    if (end > unit.First + 1 && IsGlyphFrameClose(codes[end - 1])) --end;
    return {codes.begin() + static_cast<std::ptrdiff_t>(unit.First + 1), codes.begin() + static_cast<std::ptrdiff_t>(end)};
}

float MeasurePlain(const MenuFontData::MenuFontAtlasRecord& atlas, float scale, const std::vector<std::uint32_t>& codes,
                   bool uppercase) noexcept {
    float width = 0.0F;
    for (auto code : codes) {
        if (uppercase) code = UppercaseCodepoint(code);
        if (const auto* glyph = GlyphOrFallback(atlas, code)) width += glyph->Advance * scale;
    }
    return width;
}

float FrameLabelWidth(float size, const std::vector<std::uint32_t>& label) noexcept {
    const auto& atlas = Atlas(FontStyle::Heading);
    return MeasurePlain(atlas, GlyphFrameLabelSize(size) / atlas.PixelSize, label, false);
}

float UnitAdvance(FontStyle font, float size, const std::vector<std::uint32_t>& codes, const TextUnit& unit,
                  bool uppercase) noexcept {
    if (unit.Icon) return GlyphIconAdvance(size);
    if (unit.Frame) return GlyphFrameAdvance(*unit.Frame, size, FrameLabelWidth(size, FrameLabel(codes, unit)));
    const auto& atlas = Atlas(font);
    const auto code = uppercase ? UppercaseCodepoint(codes[unit.First]) : codes[unit.First];
    const auto* glyph = GlyphOrFallback(atlas, code);
    return glyph != nullptr ? glyph->Advance * size / atlas.PixelSize : 0.0F;
}

float MeasureCodepoints(FontStyle font, float size, const std::vector<std::uint32_t>& codes, bool uppercase) {
    float width = 0.0F;
    for (const auto& unit : SplitUnits(codes)) width += UnitAdvance(font, size, codes, unit, uppercase);
    return width;
}

std::string EncodeLabel(const std::vector<std::uint32_t>& label) {
    std::string out;
    for (const auto code : label) EncodeUtf8(code, out);
    return out;
}

} // namespace

std::vector<std::uint32_t> DecodeUtf8(std::string_view utf8) {
    std::vector<std::uint32_t> codes;
    codes.reserve(utf8.size());
    for (std::size_t index = 0; index < utf8.size();) {
        const auto byte = static_cast<unsigned char>(utf8[index]);
        std::uint32_t code = byte;
        std::size_t length = 1;
        if (byte >= 0xF0U) {
            code = byte & 0x07U;
            length = 4;
        } else if (byte >= 0xE0U) {
            code = byte & 0x0FU;
            length = 3;
        } else if (byte >= 0xC0U) {
            code = byte & 0x1FU;
            length = 2;
        }
        if (index + length > utf8.size()) {
            codes.push_back(static_cast<std::uint32_t>('?'));
            break;
        }
        for (std::size_t extra = 1; extra < length; ++extra) {
            code = (code << 6U) | (static_cast<unsigned char>(utf8[index + extra]) & 0x3FU);
        }
        codes.push_back(code);
        index += length;
    }
    return codes;
}

std::string UppercaseUtf8(std::string_view utf8) {
    std::string out;
    out.reserve(utf8.size());
    for (const auto code : DecodeUtf8(utf8)) EncodeUtf8(UppercaseCodepoint(code), out);
    return out;
}

FontMetrics MeasureFont(FontStyle font, float size) noexcept {
    const auto& atlas = Atlas(font);
    const float scale = size / atlas.PixelSize;
    return {atlas.Ascent * scale, atlas.Descent * scale};
}

float MeasureText(FontStyle font, float size, std::string_view utf8, bool uppercase) {
    return MeasureCodepoints(font, size, DecodeUtf8(utf8), uppercase);
}

float AppendText(std::vector<oot3d::ui::UiPrimitive>& output, const TextStyle& style, float x, float baselineY,
                 std::string_view utf8) {
    const auto& atlas = Atlas(style.Font);
    const float scale = style.Size / atlas.PixelSize;
    const auto codes = DecodeUtf8(utf8);
    const auto units = SplitUnits(codes);
    float width = 0.0F;
    for (const auto& unit : units) width += UnitAdvance(style.Font, style.Size, codes, unit, style.Uppercase);
    float pen = x;
    if (style.Align == TextAlign::Center) pen -= width * 0.5F;
    if (style.Align == TextAlign::Right) pen -= width;
    const float atlasWidth = static_cast<float>(atlas.Width);
    const float atlasHeight = static_cast<float>(atlas.Height);
    const auto quad = [&](std::string_view texture, const oot3d::ui::UiRect& rect, const oot3d::ui::UiRect& uv,
                          const oot3d::ui::UiColor& color) {
        oot3d::ui::UiPrimitive primitive;
        primitive.subsystem = oot3d::ui::UiSubsystem::GameplayHud;
        primitive.role = oot3d::ui::UiPrimitiveRole::PauseText;
        primitive.texture.semantic_name = std::string(texture);
        primitive.destination = rect;
        primitive.uv = uv;
        primitive.color = color;
        primitive.layer = style.Layer;
        primitive.texture_alpha_only = true;
        output.push_back(std::move(primitive));
    };
    const bool heading = style.Font == FontStyle::Heading;
    // All borders first: one letter's border never covers its neighbour.
    if (style.Outline.alpha > 0.0F) {
        const auto& layout = OutlineCells(style.Font);
        const float outlineHeight = static_cast<float>(layout.Height);
        float at = pen;
        for (const auto& unit : units) {
            const float advance = UnitAdvance(style.Font, style.Size, codes, unit, style.Uppercase);
            const auto code = style.Uppercase ? UppercaseCodepoint(codes[unit.First]) : codes[unit.First];
            const auto* glyph = unit.Icon || unit.Frame ? nullptr : GlyphOrFallback(atlas, code);
            if (glyph != nullptr && glyph->Width != 0U && glyph->Height != 0U) {
                const auto& cell = layout.Cells[static_cast<std::size_t>(glyph - atlas.Glyphs.data())];
                const float width = static_cast<float>(glyph->Width + 2 * kOutline);
                const float height = static_cast<float>(glyph->Height + 2 * kOutline);
                quad(heading ? kHeadingOutlineTexture : kBodyOutlineTexture,
                     {at + static_cast<float>(glyph->Left - kOutline) * scale,
                      baselineY + static_cast<float>(glyph->Top - kOutline) * scale, width * scale, height * scale},
                     {static_cast<float>(cell.first) / static_cast<float>(kOutlineAtlasWidth),
                      static_cast<float>(cell.second) / outlineHeight, width / static_cast<float>(kOutlineAtlasWidth),
                      height / outlineHeight},
                     style.Outline);
            }
            at += advance;
        }
    }
    for (const auto& unit : units) {
        const float advance = UnitAdvance(style.Font, style.Size, codes, unit, style.Uppercase);
        if (unit.Icon) {
            AppendGlyphIcon(output, *unit.Icon, pen, baselineY, style.Size, style.Color, style.Layer);
        } else if (unit.Frame) {
            AppendGlyphFrame(output, *unit.Frame, pen, baselineY, style.Size, advance, style.Color, style.Layer);
            const TextStyle label{FontStyle::Heading, GlyphFrameLabelSize(style.Size),
                                  GlyphFrameLabelColor(*unit.Frame, style.Color), TextAlign::Center, false, style.Layer};
            AppendText(output, label, pen + advance * 0.5F, GlyphFrameLabelBaseline(baselineY, style.Size),
                       EncodeLabel(FrameLabel(codes, unit)));
        } else {
            auto code = codes[unit.First];
            if (style.Uppercase) code = UppercaseCodepoint(code);
            const auto* glyph = GlyphOrFallback(atlas, code);
            if (glyph != nullptr && glyph->Width != 0U && glyph->Height != 0U) {
                quad(heading ? kHeadingFontTexture : kBodyFontTexture,
                     {pen + static_cast<float>(glyph->Left) * scale, baselineY + static_cast<float>(glyph->Top) * scale,
                      static_cast<float>(glyph->Width) * scale, static_cast<float>(glyph->Height) * scale},
                     {static_cast<float>(glyph->X) / atlasWidth, static_cast<float>(glyph->Y) / atlasHeight,
                      static_cast<float>(glyph->Width) / atlasWidth, static_cast<float>(glyph->Height) / atlasHeight},
                     style.Color);
            }
        }
        pen += advance;
    }
    return width;
}

std::vector<std::string> WrapText(FontStyle font, float size, std::string_view utf8, float maxWidth) {
    std::vector<std::string> lines;
    std::string line;
    std::size_t start = 0;
    const auto flush = [&] {
        lines.push_back(line);
        line.clear();
    };
    while (start <= utf8.size()) {
        std::size_t end = utf8.find_first_of(" \n", start);
        if (end == std::string_view::npos) end = utf8.size();
        const std::string_view word = utf8.substr(start, end - start);
        const bool newline = end < utf8.size() && utf8[end] == '\n';
        std::string candidate = line.empty() ? std::string(word) : line + " " + std::string(word);
        if (!line.empty() && MeasureText(font, size, candidate) > maxWidth) {
            flush();
            candidate = std::string(word);
        }
        line = std::move(candidate);
        if (newline) flush();
        if (end >= utf8.size()) break;
        start = end + 1;
    }
    if (!line.empty() || lines.empty()) lines.push_back(line);
    return lines;
}

std::string ElideText(FontStyle font, float size, std::string_view utf8, float maxWidth, bool uppercase) {
    if (MeasureText(font, size, utf8, uppercase) <= maxWidth) return std::string(utf8);
    const auto codes = DecodeUtf8(utf8);
    const std::string ellipsis = "\xE2\x80\xA6"; // U+2026
    const float ellipsisWidth = MeasureText(font, size, ellipsis, uppercase);
    std::string out;
    float width = 0.0F;
    // A prompt is kept whole or left out, never cut inside its label.
    for (const auto& unit : SplitUnits(codes)) {
        const float advance = UnitAdvance(font, size, codes, unit, uppercase);
        if (width + advance + ellipsisWidth > maxWidth) break;
        for (std::size_t index = unit.First; index < unit.End; ++index) EncodeUtf8(codes[index], out);
        width += advance;
    }
    return out + ellipsis;
}

bool MenuFontTextureProvider::IsMenuTexture(std::string_view semanticName) noexcept {
    return semanticName == kBodyFontTexture || semanticName == kHeadingFontTexture ||
           semanticName == kBodyOutlineTexture || semanticName == kHeadingOutlineTexture ||
           semanticName == kMenuArtTexture || PageIndex(semanticName).has_value() || PadShapeFromTextureName(semanticName).has_value() ||
           ButtonGlyphCellFromTextureName(semanticName).has_value();
}

void MenuFontTextureProvider::UpdateArt() {
    PreparePages(mMajoraPages);
    if (!mArtSource) return;
    const std::lock_guard lock(mMutex);
    if (mComposing.valid()) {
        if (mComposing.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
        StoreArt(mArt, mComposing.get());
        mArtRevision = mComposingRevision;
        mArtFinal = true;
    }
    if ((mArtFinal && mArtRevision == Revision()) || ++mArtWait % 15U != 0U) return;
    auto sources = mArtSource();
    if (sources.Provisional) return;
    mComposingRevision = Revision();
    mComposing = std::async(std::launch::async, [sources = std::move(sources)] { return ComposeMenuArt(sources); });
}

bool MenuFontTextureProvider::Resolve(const oot3d::ui::UiTextureIdentity& identity,
                                      oot3d::ui::UiTexturePixels& pixels, std::string* error) const {
    if (const auto live = mLive.find(identity.semantic_name); live != mLive.end()) return live->second(pixels);
    if (!IsMenuTexture(identity.semantic_name)) {
        if (mNext == nullptr) {
            if (error != nullptr) *error = "no texture provider for " + identity.semantic_name;
            return false;
        }
        return mNext->Resolve(identity, pixels, error);
    }
    const auto whiteWithCoverage = [](const std::uint8_t* coverage, int width, int height) {
        oot3d::ui::UiTexturePixels built;
        built.width = static_cast<std::uint16_t>(width);
        built.height = static_cast<std::uint16_t>(height);
        built.rgba8.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4U);
        for (std::size_t texel = 0; texel < built.rgba8.size() / 4U; ++texel) {
            built.rgba8[texel * 4U] = 0xFFU;
            built.rgba8[texel * 4U + 1U] = 0xFFU;
            built.rgba8[texel * 4U + 2U] = 0xFFU;
            built.rgba8[texel * 4U + 3U] = coverage[texel];
        }
        return built;
    };
    if (const auto cell = ButtonGlyphCellFromTextureName(identity.semantic_name)) {
        const auto& atlas = ButtonGlyphAtlasForCell(*cell);
        pixels.width = atlas.Width;
        pixels.height = atlas.Height;
        pixels.rgba8 = atlas.Rgba8;
        return true;
    }
    if (const auto page = PageIndex(identity.semantic_name)) {
        if (TakePage(*page, pixels)) return true;
        if (error != nullptr) *error = "cannot decode " + identity.semantic_name;
        return false;
    }
    if (const auto shape = PadShapeFromTextureName(identity.semantic_name)) {
        const auto& art = PadArtFor(*shape);
        if (art.Rgba8.empty()) {
            if (error != nullptr) *error = "cannot decode the controller picture";
            return false;
        }
        pixels.width = art.Width;
        pixels.height = art.Height;
        pixels.rgba8 = art.Rgba8;
        return true;
    }
    std::scoped_lock lock(mMutex);
    if (identity.semantic_name == kMenuArtTexture) {
        // Opened before the pictures were there: what is known now stands in.
        if (mArt.rgba8.empty()) StoreArt(mArt, ComposeMenuArt(mArtSource ? mArtSource() : MenuArtSources{}));
        mArt.provisional = mArtSource && !(mArtFinal && mArtRevision == Revision());
        pixels = mArt;
        return true;
    }
    const bool outline = identity.semantic_name == kBodyOutlineTexture || identity.semantic_name == kHeadingOutlineTexture;
    const bool heading = identity.semantic_name == kHeadingFontTexture || identity.semantic_name == kHeadingOutlineTexture;
    auto& cached = heading ? mHeading : mBody;
    if (cached.rgba8.empty()) {
        const auto& atlas = heading ? MenuFontData::kHeadingAtlas : MenuFontData::kBodyAtlas;
        int width = 0, height = 0, channels = 0;
        stbi_uc* decoded = stbi_load_from_memory(atlas.Png.data(), static_cast<int>(atlas.Png.size()), &width,
                                                 &height, &channels, 1);
        if (decoded == nullptr || width != static_cast<int>(atlas.Width) || height != static_cast<int>(atlas.Height)) {
            if (decoded != nullptr) stbi_image_free(decoded);
            if (error != nullptr) *error = "cannot decode the menu font atlas " + identity.semantic_name;
            return false;
        }
        cached = whiteWithCoverage(decoded, width, height);
        stbi_image_free(decoded);
    }
    if (outline) {
        auto& grown = heading ? mHeadingOutline : mBodyOutline;
        if (grown.rgba8.empty()) grown = BuildOutline(heading ? FontStyle::Heading : FontStyle::Body, cached);
        pixels = grown;
        return true;
    }
    pixels = cached;
    return true;
}

namespace {
const std::vector<stbi_uc>& AtlasCoverage(FontStyle font) {
    struct Decoded {
        std::vector<stbi_uc> Pixels;
        explicit Decoded(const MenuFontData::MenuFontAtlasRecord& atlas) {
            int w = 0, h = 0, channels = 0;
            stbi_uc* data = stbi_load_from_memory(atlas.Png.data(), static_cast<int>(atlas.Png.size()), &w, &h, &channels, 1);
            if (data != nullptr && w == static_cast<int>(atlas.Width) && h == static_cast<int>(atlas.Height))
                Pixels.assign(data, data + static_cast<std::size_t>(w) * static_cast<std::size_t>(h));
            if (data != nullptr) stbi_image_free(data);
        }
    };
    static const Decoded body{MenuFontData::kBodyAtlas}, heading{MenuFontData::kHeadingAtlas};
    return (font == FontStyle::Heading ? heading : body).Pixels;
}
} // namespace

float LetterAdvance(FontStyle font, std::uint32_t codepoint) noexcept {
    const auto& atlas = Atlas(font);
    const auto* glyph = FindGlyph(atlas, codepoint);
    return glyph == nullptr ? 0.0F : glyph->Advance / atlas.PixelSize;
}

bool PaintLetterCoverage(FontStyle font, std::uint32_t codepoint, float size, float left, float stretch, float baseline,
                         std::uint32_t width, std::uint32_t height, std::span<std::uint8_t> coverage) {
    const auto& atlas = Atlas(font);
    const auto& pixels = AtlasCoverage(font);
    const auto* glyph = FindGlyph(atlas, codepoint);
    if (glyph == nullptr || pixels.empty() || size <= 0.0F || stretch <= 0.0F || coverage.size() < static_cast<std::size_t>(width) * height)
        return false;
    const float scale = size / atlas.PixelSize, across = scale * stretch;
    const float x0 = left + glyph->Left * across, y0 = baseline + glyph->Top * scale;
    // The atlas' soft rim is one texel wide; larger, it is made one pixel again.
    const float sharpen = std::max(scale, 1.0F);
    const auto texel = [&](int x, int y) {
        if (x < 0 || y < 0 || x >= glyph->Width || y >= glyph->Height) return 0.0F;
        return static_cast<float>(pixels[static_cast<std::size_t>(glyph->Y + y) * atlas.Width + static_cast<std::size_t>(glyph->X + x)]) / 255.0F;
    };
    for (std::uint32_t y = 0; y < height; ++y)
        for (std::uint32_t x = 0; x < width; ++x) {
            const float u = (static_cast<float>(x) + 0.5F - x0) / across - 0.5F, v = (static_cast<float>(y) + 0.5F - y0) / scale - 0.5F;
            const int u0 = static_cast<int>(std::floor(u)), v0 = static_cast<int>(std::floor(v));
            const float s = u - static_cast<float>(u0), t = v - static_cast<float>(v0);
            const float value = (texel(u0, v0) * (1.0F - s) + texel(u0 + 1, v0) * s) * (1.0F - t) +
                                (texel(u0, v0 + 1) * (1.0F - s) + texel(u0 + 1, v0 + 1) * s) * t;
            coverage[static_cast<std::size_t>(y) * width + x] =
                static_cast<std::uint8_t>(std::lround(std::clamp((value - 0.5F) * sharpen + 0.5F, 0.0F, 1.0F) * 255.0F));
        }
    return true;
}

bool PaintLetter(FontStyle font, std::uint32_t codepoint, float size, float centre, float baseline, float border,
                 std::uint8_t borderInk, std::uint32_t width, std::uint32_t height, std::span<std::uint8_t> ink,
                 std::span<std::uint8_t> coverage) {
    const auto& atlas = Atlas(font);
    const auto& pixels = AtlasCoverage(font);
    const auto* glyph = FindGlyph(atlas, codepoint);
    const std::size_t count = static_cast<std::size_t>(width) * height;
    if (glyph == nullptr || pixels.empty() || size <= 0.0F || ink.size() < count || coverage.size() < count) return false;
    const float scale = size / atlas.PixelSize;
    const float left = centre - glyph->Width * scale * 0.5F, top = baseline + glyph->Top * scale;
    const auto texel = [&](int x, int y) {
        if (x < 0 || y < 0 || x >= glyph->Width || y >= glyph->Height) return 0.0F;
        return static_cast<float>(pixels[static_cast<std::size_t>(glyph->Y + y) * atlas.Width + static_cast<std::size_t>(glyph->X + x)]) / 255.0F;
    };
    std::vector<float> letter(count);
    for (std::uint32_t y = 0; y < height; ++y)
        for (std::uint32_t x = 0; x < width; ++x) {
            const float u = (static_cast<float>(x) + 0.5F - left) / scale - 0.5F, v = (static_cast<float>(y) + 0.5F - top) / scale - 0.5F;
            const int u0 = static_cast<int>(std::floor(u)), v0 = static_cast<int>(std::floor(v));
            const float fu = u - static_cast<float>(u0), fv = v - static_cast<float>(v0);
            letter[static_cast<std::size_t>(y) * width + x] =
                (texel(u0, v0) * (1.0F - fu) + texel(u0 + 1, v0) * fu) * (1.0F - fv) +
                (texel(u0, v0 + 1) * (1.0F - fu) + texel(u0 + 1, v0 + 1) * fu) * fv;
        }
    const int reach = static_cast<int>(std::ceil(border)) + 1;
    for (int y = 0; y < static_cast<int>(height); ++y)
        for (int x = 0; x < static_cast<int>(width); ++x) {
            float covered = letter[static_cast<std::size_t>(y) * width + static_cast<std::size_t>(x)];
            const float light = covered;
            for (int dy = -reach; dy <= reach; ++dy)
                for (int dx = -reach; dx <= reach; ++dx) {
                    const int nx = x + dx, ny = y + dy;
                    if (nx < 0 || ny < 0 || nx >= static_cast<int>(width) || ny >= static_cast<int>(height)) continue;
                    const float near = std::clamp(border + 0.5F - std::sqrt(static_cast<float>(dx * dx + dy * dy)), 0.0F, 1.0F);
                    covered = std::max(covered, near * letter[static_cast<std::size_t>(ny) * width + static_cast<std::size_t>(nx)]);
                }
            const auto at = static_cast<std::size_t>(y) * width + static_cast<std::size_t>(x);
            const float inside = covered > 0.0F ? light / covered : 0.0F;
            ink[at] = static_cast<std::uint8_t>(std::lround(static_cast<float>(borderInk) + (255.0F - static_cast<float>(borderInk)) * inside));
            coverage[at] = static_cast<std::uint8_t>(std::lround(covered * 255.0F));
        }
    return true;
}

} // namespace Oot3dNativeGame::Menu
