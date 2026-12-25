#include "oot3d_system_font_redraw.h"

#include <algorithm>
#include <utility>

namespace Oot3dNativeGame {
namespace {
constexpr std::uint8_t kPicaLa4 = 9U;
constexpr std::size_t kCellBytes = SystemFontRedraw::kCellWidth * SystemFontRedraw::kCellHeight;
constexpr std::size_t kKeptSheets = 8U;

std::size_t Pixel(std::uint32_t x, std::uint32_t y, std::uint32_t width) {
    const auto morton = [](std::uint32_t v) { return (v & 1U) | ((v & 2U) << 1U) | ((v & 4U) << 2U); };
    return ((y / 8) * (width / 8) + x / 8) * 64 + morton(x & 7U) + 2 * morton(y & 7U);
}
// The colour of a pixel nobody sees is not part of the letter.
std::uint8_t Visible(std::uint8_t pixel) { return (pixel & 15U) != 0U ? pixel : 0U; }
std::uint32_t U16(std::span<const std::uint8_t> bytes, std::size_t at) {
    return bytes[at] | (static_cast<std::uint32_t>(bytes[at + 1]) << 8U);
}
} // namespace

bool SystemFontRedraw::Load(std::span<const std::uint8_t> qbf, Painter painter, std::string* error) {
    mLetters.clear();
    mDrawn.clear();
    mSheets.clear();
    mPainter = std::move(painter);
    const auto fail = [&] {
        mLetters.clear();
        if (error) *error = "not the 8x16 system font";
        return false;
    };
    if (!mPainter || qbf.size() < 16U || !std::equal(qbf.begin(), qbf.begin() + 4, "QBF1") || qbf[12] != 8U ||
        qbf[13] != kCellWidth || qbf[14] != kCellHeight)
        return fail();
    const std::size_t characters = U16(qbf, 4), glyphs = U16(qbf, 6), pixels = 16U + characters * 8U;
    if (qbf.size() != pixels + glyphs * kCellBytes) return fail();
    for (std::size_t index = 0; index < characters; ++index) {
        auto code = static_cast<char32_t>(U16(qbf, 16U + index * 8U));
        const auto glyph = U16(qbf, 18U + index * 8U);
        if (glyph >= glyphs) return fail();
        // The wide forms of ASCII share the narrow ones' pictures.
        if (code >= 0xFF01U && code <= 0xFF5EU) code -= 0xFEE0U;
        std::string cell(kCellBytes, '\0');
        bool drawn = false;
        std::size_t left = kCellWidth, right = 0U;
        for (std::size_t i = 0; i < kCellBytes; ++i) {
            const auto value = Visible(qbf[pixels + glyph * kCellBytes + i]);
            cell[i] = static_cast<char>(value);
            drawn = drawn || value != 0U;
            // Its solid pixels only: a faint shadow hangs over the edges.
            if ((value & 15U) == 15U) {
                left = std::min(left, i % kCellWidth);
                right = std::max(right, i % kCellWidth + 1U);
            }
        }
        if (!drawn) continue;
        const auto [known, added] = mLetters.emplace(
            std::move(cell), Character{code, left < right ? static_cast<float>(left + right) * 0.5F : kCellWidth * 0.5F});
        if (!added) known->second.Code = std::min(known->second.Code, code);
    }
    return Loaded() || fail();
}

const std::vector<std::uint8_t>& SystemFontRedraw::Letter(const Character& character) {
    const auto [entry, added] = mDrawn.try_emplace(character.Code);
    if (added) {
        constexpr std::uint32_t width = kCellWidth * kDensity, height = kCellHeight * kDensity;
        std::vector<std::uint8_t> ink(width * height), coverage(width * height);
        if (mPainter(character.Code, character.Centre * kDensity, width, height, ink, coverage)) {
            entry->second.resize(width * height);
            for (std::size_t i = 0; i < ink.size(); ++i)
                entry->second[i] = static_cast<std::uint8_t>(((ink[i] + 8U) / 17U) << 4U | (coverage[i] + 8U) / 17U);
        }
    }
    return entry->second;
}

const SystemFontRedraw::Sheet& SystemFontRedraw::Redraw(std::span<const std::uint8_t> native, std::uint32_t width,
                                                        std::uint32_t height) {
    const auto known = std::find_if(mSheets.begin(), mSheets.end(), [&](const Sheet& sheet) {
        return sheet.Native.size() == native.size() && std::equal(native.begin(), native.end(), sheet.Native.begin());
    });
    if (known != mSheets.end()) {
        std::rotate(known, known + 1, mSheets.end());
        return mSheets.back();
    }
    if (mSheets.size() >= kKeptSheets) mSheets.erase(mSheets.begin());
    Sheet sheet;
    sheet.Native.assign(native.begin(), native.end());

    struct Cell { std::uint32_t X, Y; const std::vector<std::uint8_t>* Drawn; };
    std::vector<Cell> cells;
    std::size_t letters = 0U;
    std::string pixels(kCellBytes, '\0');
    for (std::uint32_t top = 0; top < height; top += kCellHeight)
        for (std::uint32_t left = 0; left < width; left += kCellWidth) {
            bool drawn = false;
            for (std::uint32_t i = 0; i < kCellBytes; ++i) {
                const auto value = Visible(native[Pixel(left + i % kCellWidth, top + i / kCellWidth, width)]);
                pixels[i] = static_cast<char>(value);
                drawn = drawn || value != 0U;
            }
            if (!drawn) continue;
            const auto letter = mLetters.find(pixels);
            const std::vector<std::uint8_t>* hd = letter != mLetters.end() ? &Letter(letter->second) : nullptr;
            if (hd != nullptr && hd->empty()) hd = nullptr;
            letters += hd != nullptr ? 1U : 0U;
            cells.push_back({left, top, hd});
        }
    // Another picture of the same format may hold a cell that looks like a dot.
    if (letters != 0U && letters * 2U > cells.size()) {
        const std::uint32_t hdWidth = width * kDensity;
        auto encoded = std::make_shared<std::vector<std::uint8_t>>(native.size() * kDensity * kDensity, std::uint8_t{0});
        for (const auto& cell : cells)
            for (std::uint32_t y = 0; y < kCellHeight * kDensity; ++y)
                for (std::uint32_t x = 0; x < kCellWidth * kDensity; ++x)
                    (*encoded)[Pixel(cell.X * kDensity + x, cell.Y * kDensity + y, hdWidth)] =
                        cell.Drawn != nullptr ? (*cell.Drawn)[y * kCellWidth * kDensity + x]
                                              : native[Pixel(cell.X + x / kDensity, cell.Y + y / kDensity, width)];
        sheet.Hash = HashOot3dPicaSnapshot(*encoded);
        sheet.Encoded = std::move(encoded);
        ++Rebuilds;
    }
    mSheets.push_back(std::move(sheet));
    return mSheets.back();
}

void SystemFontRedraw::Resolve(const Oot3dPicaTextureState& texture, Oot3dPicaResourceSnapshot& resource) {
    if (!Loaded() || texture.Format != kPicaLa4 || texture.MaxMipLevel != 0U || texture.Width % kCellWidth != 0U ||
        texture.Height % kCellHeight != 0U || texture.Width > 512U || texture.Height > 512U)
        return;
    const auto native = resource.ResolvedBytes();
    if (native.empty() || native.size() != static_cast<std::size_t>(texture.Width) * texture.Height) return;
    const auto& sheet = Redraw(native, texture.Width, texture.Height);
    if (!sheet.Encoded) return;
    resource.SharedBytes = sheet.Encoded;
    resource.Bytes.clear();
    resource.ReplacementWidth = static_cast<std::uint16_t>(texture.Width * kDensity);
    resource.ReplacementHeight = static_cast<std::uint16_t>(texture.Height * kDensity);
    resource.ContentHash = resource.BaseLevelContentHash = sheet.Hash;
    resource.ContentHashAvailable = resource.BaseLevelContentHashAvailable = true;
    ++Replacements;
}

} // namespace Oot3dNativeGame
