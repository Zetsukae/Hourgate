#include "oot3d_menu_file_screen.h"

#include "oot3d_menu_font.h"
#include "oot3d_menu_pages.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <future>
#include <string_view>
#include <vector>

namespace Oot3dNativeGame::Menu {
namespace {

struct Cell {
    std::uint32_t X, Y, Width, Height; // native pixels
};
// The same places as in art/paint_menu_art.py.
constexpr Cell kBoard{0, 152, 288, 44}, kChosenBoard{0, 256, 288, 44}, kHeading{268, 203, 20, 34};
constexpr std::uint32_t kPainted = 8U, kPaintedWidth = 512U, kPaintedHeight = 304U;
// The shadows the game lays under its stones: they have the stones' outline.
constexpr std::array<Cell, 5> kShadows{{{0, 56, 72, 50}, {128, 15, 16, 39}, {224, 32, 32, 40}, {224, 96, 32, 53}, {262, 198, 26, 44}}};
constexpr std::array<Cell, 9> kButtons{{{20, 200, 120, 48}, {160, 200, 96, 32}, {80, 56, 120, 48}, {80, 104, 120, 48}, {144, 24, 80, 32},
                                        {256, 0, 80, 32}, {392, 0, 120, 48}, {392, 48, 120, 48}, {392, 96, 120, 48}}};
struct Words {
    std::string_view Folder;
    std::array<const char*, kButtons.size()> Labels;
};
constexpr std::array<Words, 5> kWords{{
    {"_EU_ENGLISH", {"Start", "Options", "Yes", "No", "Copy", "Erase", "Erase", "Cancel", "Overwrite"}},
    {"_EU_GERMAN", {"Start", "Optionen", "Ja", "Nein", "Kopieren", "L\xC3\xB6schen", "L\xC3\xB6schen", "Abbruch", "\xC3\x9C" "berschreib."}},
    {"_EU_FRENCH", {"Commencer", "Options", "Oui", "Non", "Copier", "Effacer", "Effacer", "Annuler", "\xC3\x89" "craser"}},
    {"_EU_SPANISH", {"Comenzar", "Opciones", "S\xC3\xAD", "No", "Copiar", "Borrar", "Borrar", "Cancelar", "Sobrescribir"}},
    {"_EU_ITALIAN", {"Gioca", "Opzioni", "S\xC3\xAC", "No", "Copia", "Elimina", "Elimina", "Annulla", "Sovrascrivi"}},
}};

struct Sheet {
    std::span<std::uint8_t> Pixels;
    std::uint32_t Width, Scale;
    [[nodiscard]] std::uint8_t* At(std::uint32_t x, std::uint32_t y) const {
        return &Pixels[(static_cast<std::size_t>(y) * Width + x) * 4U];
    }
};

const std::uint8_t* Native(std::span<const std::uint8_t> rgba8, std::uint32_t width, std::uint32_t scale, std::uint32_t x, std::uint32_t y) {
    return &rgba8[(static_cast<std::size_t>(y * scale + scale / 2U) * width + x * scale + scale / 2U) * 4U];
}

bool IsBoards(std::span<const std::uint8_t> rgba8, std::uint32_t width, std::uint32_t height, std::uint32_t scale) noexcept {
    if (width != 512U * scale || height != 256U * scale) return false;
    const auto alpha = [&](std::uint32_t x, std::uint32_t y) { return Native(rgba8, width, scale, x, y)[3]; };
    for (const auto& cell : kButtons)
        if (alpha(cell.X + cell.Width / 2U, cell.Y + 6U) < 200U || alpha(cell.X + 10U, cell.Y + cell.Height / 2U) < 200U) return false;
    for (std::uint32_t x = 20U; x < 280U; x += 20U)
        if (alpha(x, 174U) < 200U) return false;
    for (const auto& [x, y] : {std::array{8U, 224U}, {350U, 100U}, {350U, 200U}, {450U, 200U}, {150U, 215U}, {270U, 80U}})
        if (alpha(x, y) > 24U) return false;
    return true;
}

// The cursor: yellow corners, red ones, and the glowing pair, 32 pixels each.
bool IsCursor(std::span<const std::uint8_t> rgba8, std::uint32_t width, std::uint32_t height, std::uint32_t scale) noexcept {
    if (width != 128U * scale || height != 128U * scale) return false;
    const auto* yellow = Native(rgba8, width, scale, 4U, 4U);
    const auto* red = Native(rgba8, width, scale, 36U, 4U);
    return yellow[3] > 200U && yellow[0] > 180U && yellow[1] > 150U && yellow[2] < 150U && red[3] > 200U && red[0] > 150U && red[1] < 140U &&
           Native(rgba8, width, scale, 14U, 14U)[3] < 24U && Native(rgba8, width, scale, 46U, 14U)[3] < 24U;
}

// Copies a painted cell to `to`, at any scale of the sheet.
void Copy(const Sheet& sheet, const oot3d::ui::UiTexturePixels& painted, const Cell& from, const Cell& to) {
    const auto detail = painted.width / kPaintedWidth;
    const float step = static_cast<float>(detail) / static_cast<float>(sheet.Scale);
    for (std::uint32_t y = 0; y < to.Height * sheet.Scale; ++y)
        for (std::uint32_t x = 0; x < to.Width * sheet.Scale; ++x) {
            const auto u = std::min(from.X * detail + static_cast<std::uint32_t>((static_cast<float>(x) + 0.5F) * step), painted.width - 1U);
            const auto v = std::min(from.Y * detail + static_cast<std::uint32_t>((static_cast<float>(y) + 0.5F) * step), painted.height - 1U);
            const auto* source = &painted.rgba8[(static_cast<std::size_t>(v) * painted.width + u) * 4U];
            std::copy_n(source, 4U, sheet.At(to.X * sheet.Scale + x, to.Y * sheet.Scale + y));
        }
}

bool ReadPainted(oot3d::ui::UiTexturePixels& painted) {
    const auto page = PageIndex(kFileSheet);
    return page && TakePage(*page, painted) && painted.width == kPaintedWidth * kPainted && painted.height == kPaintedHeight * kPainted;
}

// The boards at the game's own size.
oot3d::ui::UiTexturePixels ReadSmall() {
    oot3d::ui::UiTexturePixels large, small;
    if (!ReadPainted(large)) return small;
    small.width = kPaintedWidth;
    small.height = kPaintedHeight;
    small.rgba8.resize(static_cast<std::size_t>(kPaintedWidth) * kPaintedHeight * 4U);
    for (std::uint32_t y = 0; y < kPaintedHeight; ++y)
        for (std::uint32_t x = 0; x < kPaintedWidth; ++x) {
            std::array<std::uint32_t, 3> color{};
            std::uint32_t alpha = 0U;
            for (std::uint32_t v = 0; v < kPainted; ++v)
                for (std::uint32_t u = 0; u < kPainted; ++u) {
                    const auto* texel = &large.rgba8[(static_cast<std::size_t>(y * kPainted + v) * large.width + x * kPainted + u) * 4U];
                    for (std::size_t c = 0; c < 3U; ++c) color[c] += texel[c] * texel[3];
                    alpha += texel[3];
                }
            auto* texel = &small.rgba8[(static_cast<std::size_t>(y) * kPaintedWidth + x) * 4U];
            for (std::size_t c = 0; c < 3U && alpha != 0U; ++c) texel[c] = static_cast<std::uint8_t>(color[c] / alpha);
            texel[3] = static_cast<std::uint8_t>(alpha / (kPainted * kPainted));
        }
    return small;
}

const std::shared_future<oot3d::ui::UiTexturePixels>& SmallBoards() {
    static const std::shared_future<oot3d::ui::UiTexturePixels> small = std::async(std::launch::async, ReadSmall).share();
    return small;
}

std::uint32_t NextCode(std::string_view text, std::size_t& at) {
    const auto lead = static_cast<unsigned char>(text[at++]);
    const int more = lead >= 0xE0U ? 2 : lead >= 0xC0U ? 1 : 0;
    std::uint32_t code = more == 2 ? lead & 15U : more == 1 ? lead & 31U : lead;
    for (int i = 0; i < more && at < text.size(); ++i) code = code << 6U | (static_cast<unsigned char>(text[at++]) & 63U);
    return code;
}

using Ink = std::array<int, 3>;
constexpr Ink kInk{247, 240, 223};

void Write(const Sheet& sheet, const Cell& cell, std::string_view label, float size, Ink ink = kInk) {
    const auto width = cell.Width * sheet.Scale, height = cell.Height * sheet.Scale;
    const std::string text(label);
    const float natural = MeasureText(FontStyle::Heading, size, text), room = static_cast<float>(cell.Width) * (cell.Width > 60U ? 0.76F : 0.9F);
    if (natural > room) size *= room / natural;
    const float scale = static_cast<float>(sheet.Scale);
    float pen = (static_cast<float>(cell.Width) - MeasureText(FontStyle::Heading, size, text)) * 0.5F * scale;
    const float baseline = (static_cast<float>(cell.Height) * 0.5F + size * 0.34F) * scale;
    std::vector<std::uint8_t> word(static_cast<std::size_t>(width) * height), letter(word.size());
    for (std::size_t at = 0; at < label.size();) {
        const auto code = NextCode(label, at);
        if (PaintLetterCoverage(FontStyle::Heading, code, size * scale, pen, 1.0F, baseline, width, height, letter))
            for (std::size_t i = 0; i < word.size(); ++i) word[i] = std::max(word[i], letter[i]);
        pen += LetterAdvance(FontStyle::Heading, code) * size * scale;
    }
    const auto shift = sheet.Scale / 2U; // the shadow, half a pixel down
    for (std::uint32_t y = 0; y < height; ++y)
        for (std::uint32_t x = 0; x < width; ++x) {
            auto* texel = sheet.At(cell.X * sheet.Scale + x, cell.Y * sheet.Scale + y);
            const int cover = word[static_cast<std::size_t>(y) * width + x];
            const int dark = y >= shift && x >= shift ? word[static_cast<std::size_t>(y - shift) * width + x - shift] : 0;
            for (std::size_t c = 0; c < 3U; ++c) {
                const int ground = texel[c] * (255 - dark * 4 / 5) / 255;
                texel[c] = static_cast<std::uint8_t>(ground + (ink[c] - ground) * cover / 255);
            }
        }
}

float ButtonLetters(const Cell& cell) { return static_cast<float>(cell.Height) * (cell.Height > 40U ? 0.50F : 0.56F); }

void Clear(const Sheet& sheet, const Cell& cell) {
    for (std::uint32_t y = 0; y < cell.Height * sheet.Scale; ++y)
        std::fill_n(sheet.At(cell.X * sheet.Scale, cell.Y * sheet.Scale + y), cell.Width * sheet.Scale * 4U, std::uint8_t{0});
}

// --- The keyboard for a name, on two sheets of 512 x 512 ---------------------

constexpr Cell kKeyboard{0, 0, 324, 166};
constexpr Cell kFirstTab{33, 5, 127, 24}, kSecondTab{163, 5, 127, 24}, kBackspace{293, 59, 24, 50}, kTallSpace{293, 111, 24, 50};
constexpr std::uint32_t kKey = 24U, kKeyStep = 26U, kKeyTop = 33U;

enum class Face { Wood, Gold, Red, Dark };

// A plate with a thin frame; the wood comes from the painted board.
void Plate(const Sheet& sheet, const oot3d::ui::UiTexturePixels& painted, const Cell& cell, Face face) {
    const auto detail = painted.width / kPaintedWidth;
    const float unit = 1.0F / static_cast<float>(sheet.Scale);
    const float width = static_cast<float>(cell.Width), height = static_cast<float>(cell.Height);
    for (std::uint32_t y = 0; y < cell.Height * sheet.Scale; ++y)
        for (std::uint32_t x = 0; x < cell.Width * sheet.Scale; ++x) {
            const float px = (static_cast<float>(x) + 0.5F) * unit, py = (static_cast<float>(y) + 0.5F) * unit;
            const float edge = std::min({px, py, width - px, height - py}) - 0.6F;
            if (edge < 0.0F) continue;
            // Inside the board, away from its frame and its carving.
            const auto u = std::min(static_cast<std::uint32_t>((170.0F + std::fmod(static_cast<float>(cell.X) * 0.37F + px * 0.8F, 100.0F)) * static_cast<float>(detail)), painted.width - 1U);
            const auto v = static_cast<std::uint32_t>((152.0F + 7.0F + std::fmod(static_cast<float>(cell.Y) * 0.61F + py, 30.0F)) * static_cast<float>(detail));
            const auto* wood = &painted.rgba8[(static_cast<std::size_t>(v) * painted.width + u) * 4U];
            const float grain = static_cast<float>(wood[0] + wood[1] + wood[2]) / 135.0F;
            std::array<float, 3> color{static_cast<float>(wood[0]) * 1.12F, static_cast<float>(wood[1]) * 1.12F, static_cast<float>(wood[2]) * 1.12F};
            if (face == Face::Gold) color = {168.0F, 122.0F, 48.0F};
            if (face == Face::Red) color = {118.0F, 44.0F, 30.0F};
            if (face == Face::Dark) color = {30.0F, 22.0F, 15.0F};
            const float light = (face == Face::Wood ? 1.0F : 0.7F + 0.3F * grain) * (0.72F + 0.28F * std::clamp(edge / 4.0F, 0.0F, 1.0F));
            std::array<float, 3> line{134.0F, 104.0F, 70.0F};
            if (face == Face::Gold) line = {240.0F, 204.0F, 122.0F};
            const float rim = std::clamp((0.9F - edge) * static_cast<float>(sheet.Scale) + 0.5F, 0.0F, 1.0F);
            auto* texel = sheet.At(cell.X * sheet.Scale + x, cell.Y * sheet.Scale + y);
            for (std::size_t c = 0; c < 3U; ++c) texel[c] = static_cast<std::uint8_t>(std::clamp(color[c] * light + (line[c] - color[c] * light) * rim, 0.0F, 255.0F));
            texel[3] = 255U;
        }
}

// An arrow to the left, for the key that takes a letter back.
void BackArrow(const Sheet& sheet, const Cell& cell) {
    const float middle = static_cast<float>(cell.Width) * 0.5F, centre = static_cast<float>(cell.Height) * 0.5F, unit = 1.0F / static_cast<float>(sheet.Scale);
    for (std::uint32_t y = 0; y < cell.Height * sheet.Scale; ++y)
        for (std::uint32_t x = 0; x < cell.Width * sheet.Scale; ++x) {
            const float dx = (static_cast<float>(x) + 0.5F) * unit - middle, dy = std::abs((static_cast<float>(y) + 0.5F) * unit - centre);
            const float head = std::min(0.5F - dx, (dx + 7.5F - dy * 1.25F) * 0.62F), shaft = std::min({7.0F - dx, dx + 0.5F, 1.5F - dy});
            const float cover = std::clamp(std::max(head, shaft) * static_cast<float>(sheet.Scale) + 0.5F, 0.0F, 1.0F);
            auto* texel = sheet.At(cell.X * sheet.Scale + x, cell.Y * sheet.Scale + y);
            for (std::size_t c = 0; c < 3U; ++c) texel[c] = static_cast<std::uint8_t>(static_cast<float>(texel[c]) + (static_cast<float>(kInk[c]) - static_cast<float>(texel[c])) * cover);
        }
}

// The rows of a keyboard: where each begins and its letters, one key each.
struct Row {
    std::uint32_t Left;
    std::string_view Letters;
};
using Rows = std::array<Row, 5>;
constexpr std::array<Rows, 3> kLetterRows{{
    {{{7, "1234567890-="}, {20, "qwertyuiop"}, {33, "asdfghjkl"}, {46, "zxcvbnm,./"}, {59, ";'"}}},
    {{{7, "1234567890-="}, {20, "QWERTYUIOP"}, {33, "ASDFGHJKL"}, {46, "ZXCVBNM,./"}, {59, ";'"}}},
    {{{7, "!@#$%^&*()_+"}, {20, "QWERTYUIOP"}, {33, "ASDFGHJKL"}, {46, "ZXCVBNM<>?"}, {59, ":~"}}},
}};
constexpr Rows kAccentRows{{{7, "\u00E0\u00E1\u00E2\u00E4\u00E6\u00E8\u00E9\u00EA\u00EB\u00EC\u00ED"},
                            {7, "\u00EE\u00EF\u00F2\u00F3\u00F4\u00F6\u0153\u00F9\u00FA\u00FB\u00FC"},
                            {7, "\u00E7\u00F1\u00DF\u00C0\u00C1\u00C2\u00C4\u00C6\u00C8\u00C9\u00CA"},
                            {7, "\u00CB\u00CC\u00CD\u00CE\u00CF\u00D2\u00D3\u00D4\u00D6\u0152\u00D9"},
                            {7, "\u00DA\u00DB\u00DC\u00C7\u00D1\u00A1\u00BF\u20AC\u00A2\u00A3"}}};

void Keyboard(const Sheet& sheet, const oot3d::ui::UiTexturePixels& painted, std::uint32_t top, const Rows& rows, bool accents, int board) {
    Clear(sheet, {0, top, kKeyboard.Width, kKeyboard.Height});
    Plate(sheet, painted, {0, top, kKeyboard.Width, kKeyboard.Height}, Face::Dark);
    const auto key = [&](Cell cell, std::string_view label, float size, Face face = Face::Wood) {
        cell.Y += top;
        Plate(sheet, painted, cell, face);
        Write(sheet, cell, label, size);
    };
    // The page that is open has the red tab, as in the menus.
    key(kFirstTab, "ABC / 123", 15.0F, accents ? Face::Dark : Face::Red);
    key(kSecondTab, "\u00E0 / \u00C0", 15.0F, accents ? Face::Red : Face::Dark);
    for (std::uint32_t row = 0; row < rows.size(); ++row) {
        std::uint32_t left = rows[row].Left;
        for (std::size_t at = 0; at < rows[row].Letters.size(); left += kKeyStep) {
            const auto begin = at;
            (void)NextCode(rows[row].Letters, at);
            key({left, kKeyTop + row * kKeyStep, kKey, kKey}, rows[row].Letters.substr(begin, at - begin), 16.0F);
        }
    }
    key(kBackspace, "", 1.0F);
    BackArrow(sheet, {kBackspace.X, kBackspace.Y + top, kBackspace.Width, kBackspace.Height});
    if (accents) {
        key(kTallSpace, "Space", 9.0F);
        return;
    }
    key({7, 85, kKey, kKey}, "Caps", 9.5F, board == 1 ? Face::Gold : Face::Wood);
    key({7, 111, 37, kKey}, "Shift", 12.0F, board == 2 ? Face::Gold : Face::Wood);
    key({111, 137, 128, kKey}, "Space", 14.0F);
    key({241, 137, kKey, kKey}, "[", 16.0F);
    key({267, 137, kKey, kKey}, "]", 16.0F);
}

bool IsKeyboard(std::span<const std::uint8_t> rgba8, std::uint32_t width, std::uint32_t height, std::uint32_t scale) noexcept {
    if (width != 512U * scale || height != 512U * scale) return false;
    const auto at = [&](std::uint32_t x, std::uint32_t y) { return Native(rgba8, width, scale, x, y); };
    const auto* ground = at(3U, 100U);
    const auto* key = at(13U, 38U);
    const auto* back = at(298U, 100U);
    return ground[3] > 200U && ground[0] < 90U && key[3] > 200U && key[0] > 120U && key[0] > key[2] && back[3] > 200U && back[0] > back[2] + 24 &&
           at(330U, 20U)[3] < 24U && at(330U, 150U)[3] < 24U && at(330U, 60U)[3] < 24U;
}

struct NameWords {
    std::string_view Folder, Yes, No, Done, Cancel;
};
constexpr std::array<NameWords, 5> kNameWords{{
    {"_EU_ENGLISH", "Yes", "No", "OK", "Cancel"},
    {"_EU_GERMAN", "Ja", "Nein", "Best\u00E4tigen", "Abbrechen"},
    {"_EU_FRENCH", "Oui", "Non", "OK", "Annuler"},
    {"_EU_SPANISH", "S\u00ED", "No", "", ""},
    {"_EU_ITALIAN", "S\u00EC", "No", "", ""},
}};

void PaintKeyboard(const Sheet& sheet, const oot3d::ui::UiTexturePixels& painted, const std::string& languageFolder) {
    // The first sheet has three boards under each other, the second the accents.
    const bool letters = sheet.At(3U * sheet.Scale, 266U * sheet.Scale)[3] > 200U;
    if (letters)
        for (std::uint32_t board = 0; board < 3U; ++board) Keyboard(sheet, painted, board * kKeyboard.Height, kLetterRows[board], false, static_cast<int>(board));
    else
        Keyboard(sheet, painted, 0U, kAccentRows, true, 0);
    if (sheet.At(420U * sheet.Scale, 190U * sheet.Scale)[3] < 200U) return; // a language with the rest on the other sheet
    for (const Cell& shadow : {Cell{424, 0, 16, 37}, Cell{496, 103, 16, 38}, Cell{496, 163, 16, 54}, Cell{334, 102, 26, 42}}) Clear(sheet, shadow);
    if (!letters)
        for (const Cell& shadow : {Cell{376, 335, 34, 51}, Cell{482, 38, 30, 41}}) Clear(sheet, shadow);
    Copy(sheet, painted, kHeading, {340, 107, kHeading.Width, kHeading.Height});
    for (std::uint32_t slot = 0; slot < 8U; ++slot) {
        const Cell place{336U + slot * 22U, 80, 20, 20};
        Clear(sheet, place);
        Plate(sheet, painted, place, Face::Wood);
    }
    // The square under the letter that comes next; the game makes it blink.
    Clear(sheet, {392, 0, 20, 20});
    Plate(sheet, painted, {392, 0, 20, 20}, Face::Gold);
    const auto words = std::find_if(kNameWords.begin(), kNameWords.end(), [&](const NameWords& entry) { return languageFolder.ends_with(entry.Folder); });
    if (words == kNameWords.end()) return;
    const auto button = [&](const Cell& from, const Cell& to, std::string_view label) {
        if (label.empty()) return;
        Copy(sheet, painted, from, to);
        Write(sheet, to, label, ButtonLetters(to));
    };
    button(kButtons[2], {360, 168, 120, 48}, words->Yes);
    button(kButtons[3], {360, 224, 120, 48}, words->No);
    button(kButtons[1], {416, 336, 96, 32}, words->Done);
    button(kButtons[1], {416, 368, 96, 32}, words->Cancel);
}

// Four corners of 16 x 16 each, white with a thin dark edge or, for the glowing
// pair, a blue shine alone.
void Corners(const Sheet& sheet, std::uint32_t left, std::uint32_t top, std::uint32_t spare, bool glow) {
    for (std::uint32_t corner = 0; corner < 4U; ++corner)
        for (std::uint32_t y = 0; y < (16U - spare) * sheet.Scale; ++y)
            for (std::uint32_t x = 0; x < (16U - spare) * sheet.Scale; ++x) {
                const float unit = 1.0F / static_cast<float>(sheet.Scale);
                // Measured from the outer corner of the frame.
                float dx = (static_cast<float>(x) + 0.5F) * unit, dy = (static_cast<float>(y) + 0.5F) * unit;
                if (corner % 2U != 0U) dx = 14.0F - dx;
                if (corner >= 2U) dy = 14.0F - dy;
                // Two bars, 9 long and 1.7 thick, 3 from the cell's edge.
                const auto box = [&](float width, float height) {
                    const float px = std::max({3.0F - dx, dx - 3.0F - width, 0.0F}), py = std::max({3.0F - dy, dy - 3.0F - height, 0.0F});
                    return std::sqrt(px * px + py * py);
                };
                const float away = std::min(box(8.0F, 1.7F), box(1.7F, 8.0F));
                const float bar = std::clamp(1.0F - away * static_cast<float>(sheet.Scale), 0.0F, 1.0F);
                auto* texel = sheet.At((left + corner % 2U * 16U) * sheet.Scale + x, (top + corner / 2U * 16U) * sheet.Scale + y);
                const float shine = std::clamp(1.0F - away / 2.8F, 0.0F, 1.0F);
                if (glow) {
                    texel[0] = static_cast<std::uint8_t>(150.0F + 105.0F * bar);
                    texel[1] = static_cast<std::uint8_t>(180.0F + 75.0F * bar);
                    texel[2] = 255U;
                    texel[3] = static_cast<std::uint8_t>(255.0F * std::max(bar, shine * shine * 0.85F));
                } else {
                    const float edge = std::clamp((0.8F - away) * static_cast<float>(sheet.Scale) + 0.5F, 0.0F, 1.0F) * 0.75F;
                    for (std::size_t c = 0; c < 3U; ++c) texel[c] = static_cast<std::uint8_t>(24.0F + 231.0F * bar);
                    texel[3] = static_cast<std::uint8_t>(255.0F * std::max(bar, edge));
                }
            }
}

} // namespace

bool IsFileScreenSheet(std::span<const std::uint8_t> rgba8, std::uint32_t width, std::uint32_t height, std::uint32_t scale) noexcept {
    if (scale == 0U || rgba8.size() != static_cast<std::size_t>(width) * height * 4U) return false;
    return IsBoards(rgba8, width, height, scale) || IsKeyboard(rgba8, width, height, scale) || IsCursor(rgba8, width, height, scale);
}

void PrepareFileScreen() { SmallBoards(); }

bool PaintFileScreenSheet(std::span<std::uint8_t> rgba8, std::uint32_t width, std::uint32_t height, std::uint32_t scale,
                          const std::string& languageFolder) {
    if (!IsFileScreenSheet(rgba8, width, height, scale)) return false;
    const Sheet sheet{rgba8, width, scale};
    if (width == 128U * scale) {
        Corners(sheet, 0U, 0U, 0U, false);
        Corners(sheet, 64U, 0U, 0U, true);
        return true;
    }
    oot3d::ui::UiTexturePixels large;
    if (scale != 1U && !ReadPainted(large)) return false;
    const auto& painted = scale == 1U ? SmallBoards().get() : large;
    if (painted.rgba8.empty()) return false;
    if (height == 512U * scale) {
        PaintKeyboard(sheet, painted, languageFolder);
        return true;
    }
    // The second sheet has the board of a chosen file, blue in the game.
    const auto* stone = Native(rgba8, width, scale, 144U, 174U);
    const bool chosen = stone[2] > stone[0] + 12;
    for (const auto& shadow : kShadows) Clear(sheet, shadow);
    // The game draws a wide button with two more pixels on either side.
    for (const auto& cell : kButtons)
        if (cell.Width == 120U) {
            Clear(sheet, {cell.X - 2U, cell.Y, 2U, cell.Height});
            if (cell.X + 122U <= 512U) Clear(sheet, {cell.X + 120U, cell.Y, 2U, cell.Height});
        }
    Copy(sheet, painted, chosen ? kChosenBoard : kBoard, kBoard);
    Copy(sheet, painted, kHeading, kHeading);
    const auto words = std::find_if(kWords.begin(), kWords.end(), [&](const Words& entry) { return languageFolder.ends_with(entry.Folder); });
    if (words == kWords.end()) return true;
    for (std::size_t button = 0; button < kButtons.size(); ++button) {
        Copy(sheet, painted, kButtons[button], kButtons[button]);
        Write(sheet, kButtons[button], words->Labels[button], ButtonLetters(kButtons[button]));
    }
    return true;
}

} // namespace Oot3dNativeGame::Menu
