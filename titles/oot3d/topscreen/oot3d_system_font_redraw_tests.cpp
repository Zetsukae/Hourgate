#include "oot3d_system_font_redraw.h"

#include <iostream>
#include <stdexcept>

using namespace Oot3dNativeGame;
namespace {
void Check(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
std::size_t Pixel(std::uint32_t x, std::uint32_t y, std::uint32_t width) {
    const auto morton = [](std::uint32_t v) { return (v & 1U) | ((v & 2U) << 1U) | ((v & 4U) << 2U); };
    return ((y / 8) * (width / 8) + x / 8) * 64 + morton(x & 7U) + 2 * morton(y & 7U);
}
// Two letters, 'A' (also under its wide code) and 'B'; cells with one lit row.
std::vector<std::uint8_t> Font() {
    std::vector<std::uint8_t> bytes{'Q','B','F','1',3,0,2,0,42,0,0,0,8,8,16,4,
                                    'A',0,0,0,0,0,0,0, 'B',0,1,0,0,0,0,0, 0x21,0xFF,0,0,0,0,0,0};
    bytes.resize(40U + 256U, 0xF0U); // clear pixels carry a light colour
    for (std::size_t x = 0; x < 8; ++x) bytes[40U + 3U * 8U + x] = 0xFFU, bytes[40U + 128U + 9U * 8U + x] = 0x3FU;
    return bytes;
}
}
int main() {
    try {
        const auto font = Font();
        int painted = 0;
        std::vector<char32_t> asked;
        SystemFontRedraw redraw;
        std::string error;
        Check(!redraw.Load(std::span(font).first(100), [](auto...) { return true; }, &error) && !error.empty(), "truncated font refused");
        Check(redraw.Load(font, [&](char32_t code, float centre, std::uint32_t, std::uint32_t, std::span<std::uint8_t> ink, std::span<std::uint8_t> coverage) {
            ++painted;
            asked.push_back(code);
            Check(centre == 4.0F * SystemFontRedraw::kDensity, "the letter keeps its place");
            std::fill(ink.begin(), ink.end(), std::uint8_t{255});
            std::fill(coverage.begin(), coverage.end(), std::uint8_t{136});
            return true;
        }, &error), "font loads");
        std::vector<std::uint8_t> sheet(64U * 32U, 0x00U); // other colour under clear pixels
        const auto put = [&](std::uint32_t cellX, std::uint32_t cellY, std::uint32_t row, std::uint8_t value) {
            for (std::uint32_t x = 0; x < 8; ++x) sheet[Pixel(cellX * 8 + x, cellY * 16 + row, 64)] = value;
        };
        put(0, 0, 3, 0xFFU);
        put(2, 1, 9, 0x3FU);
        put(5, 0, 5, 0x7FU); // no letter
        Oot3dPicaTextureState texture{};
        texture.Enabled = true; texture.Width = 64; texture.Height = 32; texture.Format = 9;
        const auto resolve = [&] { Oot3dPicaResourceSnapshot s; s.Bytes = sheet; redraw.Resolve(texture, s); return s; };
        const auto result = resolve();
        constexpr auto d = SystemFontRedraw::kDensity;
        Check(result.ReplacementWidth == 64 * d && result.ReplacementHeight == 32 * d, "the sheet grows");
        const auto bytes = result.ResolvedBytes();
        Check(bytes.size() == std::size_t(64 * d) * 32 * d, "one byte a pixel");
        Check(bytes[Pixel(0, 0, 64 * d)] == 0xF8U && bytes[Pixel(3 * 8 * d - 1, 32 * d - 1, 64 * d)] == 0xF8U, "letters drawn in their cells");
        Check(bytes[Pixel(8 * d, 0, 64 * d)] == 0U, "empty cells stay clear");
        Check(bytes[Pixel(5 * 8 * d, 5 * d, 64 * d)] == 0x7FU && bytes[Pixel(5 * 8 * d, 6 * d, 64 * d)] == 0U, "an unknown cell keeps its pixels");
        Check(painted == 2 && asked[0] == U'A' && asked[1] == U'B', "wide letters share the narrow ones");
        Check(resolve().SharedBytes == result.SharedBytes && redraw.Rebuilds == 1 && painted == 2, "the sheet is kept");
        Check(result.ContentHashAvailable && result.ContentHash == HashOot3dPicaSnapshot(result.ResolvedBytes()), "content hash");
        put(5, 0, 5, 0x00U);
        Check(resolve().ContentHash != result.ContentHash && redraw.Rebuilds == 2, "a changed sheet is drawn again");
        texture.Format = 11;
        Check(resolve().ReplacementWidth == 0, "other formats are left alone");
        texture.Format = 9;
        for (std::uint32_t row = 0; row < 16; ++row) for (std::uint32_t c = 1; c < 8; ++c) put(c, 0, row, static_cast<std::uint8_t>(0x1FU + row * 16U));
        Check(resolve().ReplacementWidth == 0, "another picture is left alone");
        std::cout << "system font redraw tests passed\n";
        return 0;
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}
