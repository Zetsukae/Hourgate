#include "oot3d_menu_pad_art.h"

#include "stb_image.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace Oot3dNativeGame::Menu {
namespace {

constexpr std::array<std::string_view, static_cast<std::size_t>(PadShape::Count)> kNames{
    "triaevum/menu/pad/stick_above", "triaevum/menu/pad/cross_above", "triaevum/menu/pad/playstation"};

// The triangle, square, circle and cross in their places, as printed marks.
void PaintSymbols(PadArt& art) {
    const float texels = static_cast<float>(art.Width) / kPadArtWidth;
    const auto segment = [](float x, float y, float aX, float aY, float bX, float bY) {
        const float abX = bX - aX, abY = bY - aY;
        const float along = std::clamp(((x - aX) * abX + (y - aY) * abY) / (abX * abX + abY * abY), 0.0F, 1.0F);
        return std::hypot(x - aX - abX * along, y - aY - abY * along);
    };
    constexpr std::array<PadPoint, 4> places{{{0, -kPadFace}, {-kPadFace, 0}, {kPadFace, 0}, {0, kPadFace}}};
    for (std::size_t index = 0; index < places.size(); ++index) {
        const float centreX = kPadUpper.X + places[index].X + kPadArtWidth * 0.5F;
        const float centreY = kPadUpper.Y + places[index].Y + kPadArtHeight * 0.5F;
        for (int row = static_cast<int>((centreY - 12) * texels); row < static_cast<int>((centreY + 12) * texels); ++row) {
            for (int column = static_cast<int>((centreX - 12) * texels); column < static_cast<int>((centreX + 12) * texels); ++column) {
                const float x = (static_cast<float>(column) + 0.5F) / texels - centreX;
                const float y = (static_cast<float>(row) + 0.5F) / texels - centreY;
                float distance = 0.0F;
                switch (index) {
                case 0:
                    distance = std::min({segment(x, y, 0, -7, 7, 4.5F), segment(x, y, 7, 4.5F, -7, 4.5F), segment(x, y, -7, 4.5F, 0, -7)});
                    break;
                case 1: distance = std::abs(std::max(std::abs(x), std::abs(y)) - 5.5F); break;
                case 2: distance = std::abs(std::hypot(x, y) - 6.5F); break;
                default: distance = std::min(segment(x, y, -5.5F, -5.5F, 5.5F, 5.5F), segment(x, y, 5.5F, -5.5F, -5.5F, 5.5F)); break;
                }
                const float share = std::clamp(0.5F - (distance - 1.0F) * texels, 0.0F, 1.0F);
                auto* texel = &art.Rgba8[(static_cast<std::size_t>(row) * art.Width + static_cast<std::size_t>(column)) * 4U];
                for (int channel = 0; channel < 3; ++channel)
                    texel[channel] = static_cast<std::uint8_t>(static_cast<float>(texel[channel]) * (1.0F - share) + 226.0F * share);
            }
        }
    }
}

PadArt Load(PadShape shape) {
    const auto bytes = shape == PadShape::StickAbove ? PadArtData::kStickAbove : PadArtData::kCrossAbove;
    PadArt art;
    int width = 0, height = 0, channels = 0;
    stbi_uc* decoded = stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width, &height, &channels, 4);
    if (decoded == nullptr) return art;
    art.Width = static_cast<std::uint16_t>(width);
    art.Height = static_cast<std::uint16_t>(height);
    art.Rgba8.assign(decoded, decoded + static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4U);
    stbi_image_free(decoded);
    if (shape == PadShape::PlayStation) PaintSymbols(art);
    return art;
}

} // namespace

std::string_view PadArtTextureName(PadShape shape) noexcept { return kNames[static_cast<std::size_t>(shape)]; }

std::optional<PadShape> PadShapeFromTextureName(std::string_view name) noexcept {
    for (std::size_t index = 0; index < kNames.size(); ++index)
        if (name == kNames[index]) return static_cast<PadShape>(index);
    return std::nullopt;
}

const PadArt& PadArtFor(PadShape shape) {
    switch (shape) {
    case PadShape::CrossAbove: {
        static const PadArt art = Load(shape);
        return art;
    }
    case PadShape::PlayStation: {
        static const PadArt art = Load(shape);
        return art;
    }
    default: {
        static const PadArt art = Load(PadShape::StickAbove);
        return art;
    }
    }
}

} // namespace Oot3dNativeGame::Menu
