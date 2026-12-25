#include "oot3d_menu_art.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>

namespace Oot3dNativeGame::Menu {
namespace {

using Texel = std::array<float, 4>; // straight RGBA, 0 to 1

struct Picture {
    int Width = 0, Height = 0;
    std::vector<Texel> Texels;
    Picture(int width, int height)
        : Width(width), Height(height), Texels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height)) {}
    Texel& At(int x, int y) { return Texels[static_cast<std::size_t>(y) * static_cast<std::size_t>(Width) + static_cast<std::size_t>(x)]; }
    [[nodiscard]] const Texel& At(int x, int y) const {
        return Texels[static_cast<std::size_t>(y) * static_cast<std::size_t>(Width) + static_cast<std::size_t>(x)];
    }
};

struct Area {
    float Left, Top, Right, Bottom; // shares of the picture
};

// 77..101 of 512 and 202..248 of 256; the staff's lines are 10 apart, the first 8 down.
constexpr Area kClefArea{77.0F / 512.0F, 202.0F / 256.0F, 101.0F / 512.0F, 248.0F / 256.0F};
// An area of the source at a new size, averaging the texels each new one covers.
Picture Resample(const MenuArtPicture& source, const Area& area, int width, int height) {
    Picture result(width, height);
    const float left = area.Left * static_cast<float>(source.Width), top = area.Top * static_cast<float>(source.Height);
    const float stepX = (area.Right - area.Left) * static_cast<float>(source.Width) / static_cast<float>(width);
    const float stepY = (area.Bottom - area.Top) * static_cast<float>(source.Height) / static_cast<float>(height);
    const int samplesX = std::max(2, static_cast<int>(std::ceil(stepX)));
    const int samplesY = std::max(2, static_cast<int>(std::ceil(stepY)));
    const auto read = [&](float x, float y, int channel) {
        const int px = std::clamp(static_cast<int>(x), 0, static_cast<int>(source.Width) - 1);
        const int py = std::clamp(static_cast<int>(y), 0, static_cast<int>(source.Height) - 1);
        return static_cast<float>((*source.Rgba8)[(static_cast<std::size_t>(py) * source.Width + static_cast<std::size_t>(px)) * 4U +
                                               static_cast<std::size_t>(channel)]) / 255.0F;
    };
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            Texel sum{};
            for (int j = 0; j < samplesY; ++j) {
                for (int i = 0; i < samplesX; ++i) {
                    const float sx = left + (static_cast<float>(x) + (static_cast<float>(i) + 0.5F) / static_cast<float>(samplesX)) * stepX;
                    const float sy = top + (static_cast<float>(y) + (static_cast<float>(j) + 0.5F) / static_cast<float>(samplesY)) * stepY;
                    const float alpha = read(sx, sy, 3);
                    for (int c = 0; c < 3; ++c) sum[static_cast<std::size_t>(c)] += read(sx, sy, c) * alpha;
                    sum[3] += alpha;
                }
            }
            auto& texel = result.At(x, y);
            if (sum[3] > 0.0F) for (std::size_t c = 0; c < 3U; ++c) texel[c] = sum[c] / sum[3];
            texel[3] = sum[3] / static_cast<float>(samplesX * samplesY);
        }
    }
    return result;
}

// How far a point lies inside a rectangle whose corners are cut at 45 degrees.
float CutDepth(float x, float y, float left, float top, float right, float bottom, float cut) {
    const float side = std::min({x - left, right - x, y - top, bottom - y});
    const float across = std::min(x - left, right - x) + std::min(y - top, bottom - y);
    return std::min(side, (across - cut) * 0.70711F);
}

float Cover(float depth) { return std::clamp(depth + 0.5F, 0.0F, 1.0F); }

using Paint = std::function<Texel(int x, int y)>;

void Put(MenuArtImage& atlas, const MenuArtCell& cell, const Paint& paint) {
    const int left = static_cast<int>(cell.X), top = static_cast<int>(cell.Y);
    const int width = static_cast<int>(cell.Width), height = static_cast<int>(cell.Height);
    // One more texel around the cell repeats its rim for the filter.
    for (int y = -1; y <= height; ++y) {
        for (int x = -1; x <= width; ++x) {
            const Texel texel = paint(std::clamp(x, 0, width - 1), std::clamp(y, 0, height - 1));
            const std::size_t at = (static_cast<std::size_t>(top + y) * atlas.Width + static_cast<std::size_t>(left + x)) * 4U;
            for (std::size_t c = 0; c < 4U; ++c)
                atlas.Rgba8[at + c] = static_cast<std::uint8_t>(std::lround(std::clamp(texel[c], 0.0F, 1.0F) * 255.0F));
        }
    }
}

void Put(MenuArtImage& atlas, const MenuArtCell& cell, const Picture& picture, bool mirrored = false) {
    Put(atlas, cell, [&](int x, int y) { return picture.At(mirrored ? picture.Width - 1 - x : x, y); });
}

} // namespace

MenuArtImage ComposeMenuArt(const MenuArtSources& sources) {
    MenuArtImage atlas{kMenuArtWidth, kMenuArtHeight,
                       std::vector<std::uint8_t>(static_cast<std::size_t>(kMenuArtWidth) * kMenuArtHeight * 4U)};
    const auto usable = [](const std::optional<MenuArtPicture>& image) {
        return image && image->Width != 0U && image->Height != 0U && image->Rgba8 &&
               image->Rgba8->size() == static_cast<std::size_t>(image->Width) * image->Height * 4U;
    };
    const float slot = kSlotCell.Width;
    constexpr float kCut = 18.0F;
    Put(atlas, kSlotCell, [&](int x, int y) {
        const float depth = CutDepth(static_cast<float>(x) + 0.5F, static_cast<float>(y) + 0.5F, 0.0F, 0.0F, slot, slot, kCut);
        return Texel{1.0F, 1.0F, 1.0F, Cover(depth)};
    });
    Put(atlas, kSlotLineCell, [&](int x, int y) {
        const float depth = CutDepth(static_cast<float>(x) + 0.5F, static_cast<float>(y) + 0.5F, 0.0F, 0.0F, slot, slot, kCut);
        return Texel{1.0F, 1.0F, 1.0F, std::clamp(1.4F - std::abs(depth - 6.0F), 0.0F, 1.0F)};
    });

    if (usable(sources.OcarinaPage)) {
        Picture clef = Resample(*sources.OcarinaPage, kClefArea, static_cast<int>(kClefCell.Width), static_cast<int>(kClefCell.Height));
        for (auto& texel : clef.Texels) {
            // Red on black: how red it is says how much of it there is.
            const float level = std::clamp((texel[0] * texel[3] - 0.16F) / 0.34F, 0.0F, 1.0F);
            const float lift = std::max(texel[0], 0.50F) / std::max(texel[0], 0.02F);
            for (std::size_t c = 0; c < 3U; ++c) texel[c] = std::min(texel[c] * lift, 1.0F);
            texel[3] = level;
        }
        Put(atlas, kClefCell, clef);
    }
    Put(atlas, kShadeCell, [&](int x, int) {
        const float t = 1.0F - static_cast<float>(x) / (kShadeCell.Width - 1.0F);
        return Texel{1.0F, 1.0F, 1.0F, t * t * (3.0F - 2.0F * t)};
    });
    return atlas;
}

} // namespace Oot3dNativeGame::Menu
