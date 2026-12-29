#include "oot3d/renderer/map_texture_redraw.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <future>
#include <thread>
#include <cstddef>
#include <utility>

namespace Oot3d::Renderer {
namespace {

constexpr float kLandLevel = 70.0F; // below: the map's black border

struct Plane {
    int Width = 0;
    int Height = 0;
    std::vector<float> Values;
    Plane(int width, int height)
        : Width(width), Height(height),
          Values(static_cast<size_t>(width) * static_cast<size_t>(height)) {}
    float& At(int x, int y) { return Values[static_cast<size_t>(y) * Width + x]; }
    [[nodiscard]] float At(int x, int y) const {
        return Values[static_cast<size_t>(y) * Width + x];
    }
    [[nodiscard]] float Clamped(int x, int y) const {
        return At(std::clamp(x, 0, Width - 1), std::clamp(y, 0, Height - 1));
    }
};

float SmoothStep(float value, float low, float high) {
    const float t = std::clamp((value - low) / (high - low), 0.0F, 1.0F);
    return t * t * (3.0F - 2.0F * t);
}

Plane Blur(const Plane& source, float sigma) {
    const int radius = static_cast<int>(3.0F * sigma + 1.0F);
    std::vector<float> kernel(static_cast<size_t>(2 * radius + 1));
    float sum = 0.0F;
    for (int i = -radius; i <= radius; ++i) {
        kernel[i + radius] = std::exp(-static_cast<float>(i * i) / (2.0F * sigma * sigma));
        sum += kernel[i + radius];
    }
    for (float& weight : kernel) weight /= sum;
    Plane across(source.Width, source.Height), result(source.Width, source.Height);
    for (int y = 0; y < source.Height; ++y)
        for (int x = 0; x < source.Width; ++x) {
            float value = 0.0F;
            for (int i = -radius; i <= radius; ++i)
                value += kernel[i + radius] * source.At(std::clamp(x + i, 0, source.Width - 1), y);
            across.At(x, y) = value;
        }
    for (int i = -radius; i <= radius; ++i)
        for (int y = 0; y < source.Height; ++y) {
            const int from = std::clamp(y + i, 0, source.Height - 1);
            for (int x = 0; x < source.Width; ++x)
                result.At(x, y) += kernel[i + radius] * across.At(x, from);
        }
    return result;
}

std::array<float, 4> Weights(float t, bool cubic) {
    if (!cubic) return {0.0F, 1.0F - t, t, 0.0F};
    const float t2 = t * t, t3 = t2 * t; // Catmull-Rom
    return {-0.5F * t + t2 - 0.5F * t3, 1.0F - 2.5F * t2 + 1.5F * t3,
            0.5F * t + 2.0F * t2 - 1.5F * t3, -0.5F * t2 + 0.5F * t3};
}

Plane Enlarge(const Plane& source, bool cubic) {
    constexpr int kScale = static_cast<int>(kMapRedrawScale);
    Plane result(source.Width * kScale, source.Height * kScale);
    const auto locate = [](int index, int& first) {
        const float position = (static_cast<float>(index) + 0.5F) / kScale - 0.5F;
        first = static_cast<int>(std::floor(position));
        return position - static_cast<float>(first);
    };
    for (int y = 0; y < result.Height; ++y) {
        int row = 0;
        const auto vertical = Weights(locate(y, row), cubic);
        for (int x = 0; x < result.Width; ++x) {
            int column = 0;
            const auto horizontal = Weights(locate(x, column), cubic);
            float value = 0.0F;
            for (int j = 0; j < 4; ++j) {
                if (vertical[j] == 0.0F) continue;
                float line = 0.0F;
                for (int i = 0; i < 4; ++i)
                    line += horizontal[i] * source.Clamped(column + i - 1, row + j - 1);
                value += vertical[j] * line;
            }
            result.At(x, y) = value;
        }
    }
    return result;
}

Plane Coverage(const Plane& mask) {
    Plane result = Blur(Enlarge(Blur(mask, 0.55F), false), 0.4F * kMapRedrawScale);
    for (float& value : result.Values) value = SmoothStep(value, 0.42F, 0.58F);
    return result;
}

float Percentile(std::vector<float> values, float share) {
    if (values.empty()) return 0.0F;
    const auto position = values.begin() + static_cast<std::ptrdiff_t>(
        share * static_cast<float>(values.size() - 1U));
    std::nth_element(values.begin(), position, values.end());
    return *position;
}

using Colour = std::array<float, 3>;

float Level(const Colour& colour) {
    return std::max({colour[0], colour[1], colour[2]});
}

// The room's wall line: light, grey and the most opaque part of the picture.
constexpr uint8_t kWallAlpha = 140U;
constexpr uint8_t kWallLevel = 110U;

bool IsWall(const uint8_t* pixel) {
    return pixel[3] >= kWallAlpha && std::min({pixel[0], pixel[1], pixel[2]}) >= kWallLevel;
}

// Colour times alpha, and alpha: averages of these ignore clear pixels.
using Premultiplied = std::array<Plane, 4>;

// Spreads the known pixels into the unknown ones around them.
void Spread(Premultiplied& picture, std::vector<uint8_t> known, int passes) {
    const int w = picture[0].Width, h = picture[0].Height;
    for (int pass = 0; pass < passes; ++pass) {
        const auto before = known;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const size_t i = static_cast<size_t>(y) * w + x;
                if (before[i] != 0U) continue;
                std::array<float, 4> sum{};
                int neighbours = 0;
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) {
                        const int nx = x + dx, ny = y + dy;
                        if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
                        if (before[static_cast<size_t>(ny) * w + nx] == 0U) continue;
                        for (size_t c = 0; c < 4U; ++c) sum[c] += picture[c].At(nx, ny);
                        ++neighbours;
                    }
                if (neighbours == 0) continue;
                for (size_t c = 0; c < 4U; ++c) picture[c].At(x, y) = sum[c] / static_cast<float>(neighbours);
                known[i] = 1U;
            }
    }
}

} // namespace

bool LooksLikeAreaMap(std::span<const uint8_t> rgba8, uint32_t width,
                      uint32_t height) noexcept {
    if (width < 64U || height < 64U || width > 256U || height > 256U) return false;
    const size_t count = static_cast<size_t>(width) * height;
    if (rgba8.size() != count * 4U) return false;
    uint8_t alpha = 0U;
    for (size_t i = 0; i < count; ++i) alpha = std::max(alpha, rgba8[i * 4U + 3U]);
    // One uniform, see-through alpha, and room left around the drawing.
    if (alpha < 85U || alpha > 170U) return false;
    size_t inside = 0U, partial = 0U, land = 0U, border = 0U, darkBorder = 0U;
    const auto alphaAt = [&](uint32_t x, uint32_t y) {
        return rgba8[(static_cast<size_t>(y) * width + x) * 4U + 3U];
    };
    for (uint32_t y = 0; y < height; ++y)
        for (uint32_t x = 0; x < width; ++x) {
            const uint8_t* pixel = &rgba8[(static_cast<size_t>(y) * width + x) * 4U];
            if (pixel[3] == 0U) continue;
            if (pixel[3] != alpha) { ++partial; continue; }
            ++inside;
            const bool dark = std::max({pixel[0], pixel[1], pixel[2]}) < kLandLevel;
            land += dark ? 0U : 1U;
            const bool edge = (x > 0U && alphaAt(x - 1U, y) == 0U) ||
                              (y > 0U && alphaAt(x, y - 1U) == 0U) ||
                              (x + 1U < width && alphaAt(x + 1U, y) == 0U) ||
                              (y + 1U < height && alphaAt(x, y + 1U) == 0U);
            if (edge) { ++border; darkBorder += dark ? 1U : 0U; }
        }
    return inside * 50U >= count && inside * 100U <= count * 85U &&
           partial * 20U <= inside && land * 3U >= inside && border >= 40U &&
           darkBorder * 100U >= border * 75U;
}

std::vector<uint8_t> RedrawAreaMap(std::span<const uint8_t> rgba8,
                                   uint32_t width, uint32_t height) {
    if (!LooksLikeAreaMap(rgba8, width, height)) return {};
    const int w = static_cast<int>(width), h = static_cast<int>(height);
    const size_t count = static_cast<size_t>(width) * height;
    std::vector<Colour> colours(count);
    std::vector<uint8_t> known(count);
    Plane insideMask(w, h), landMask(w, h);
    uint8_t alpha = 0U;
    for (size_t i = 0; i < count; ++i) alpha = std::max(alpha, rgba8[i * 4U + 3U]);
    std::vector<float> levels;
    std::array<std::vector<float>, 3> shadow;
    for (size_t i = 0; i < count; ++i) {
        for (size_t c = 0; c < 3U; ++c) colours[i][c] = rgba8[i * 4U + c];
        const bool inside = rgba8[i * 4U + 3U] * 2U >= alpha;
        const bool land = inside && Level(colours[i]) >= kLandLevel;
        insideMask.Values[i] = inside ? 1.0F : 0.0F;
        landMask.Values[i] = land ? 1.0F : 0.0F;
        known[i] = land ? 1U : 0U;
        if (land) levels.push_back(Level(colours[i]));
        else if (inside)
            for (size_t c = 0; c < 3U; ++c) shadow[c].push_back(colours[i][c]);
    }
    const float low = Percentile(levels, 0.20F), high = Percentile(levels, 0.92F);
    const float range = std::max(high - low, 1.0F);
    std::array<std::vector<float>, 3> fillSamples, inkSamples;
    for (size_t i = 0; i < count; ++i) {
        if (known[i] == 0U) continue;
        const float level = Level(colours[i]);
        for (size_t c = 0; c < 3U; ++c) {
            if (level < 0.5F * (low + high)) fillSamples[c].push_back(colours[i][c]);
            if (level >= low + 0.8F * range) inkSamples[c].push_back(colours[i][c]);
        }
    }
    Colour fill{}, ink{}, dark{};
    for (size_t c = 0; c < 3U; ++c) {
        ink[c] = Percentile(inkSamples[c], 0.5F);
        fill[c] = fillSamples[c].empty() ? ink[c] : Percentile(fillSamples[c], 0.5F);
        dark[c] = Percentile(shadow[c], 0.5F);
    }
    // The land's colours continue outward under the border, so that the ink of
    // the coast does not mix with the black beside it.
    for (int pass = 0; pass < 4; ++pass) {
        const auto before = colours;
        const auto knownBefore = known;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const size_t i = static_cast<size_t>(y) * width + x;
                if (knownBefore[i] != 0U) continue;
                Colour sum{};
                int neighbours = 0;
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) {
                        const int nx = x + dx, ny = y + dy;
                        if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
                        const size_t n = static_cast<size_t>(ny) * width + nx;
                        if (knownBefore[n] == 0U) continue;
                        for (size_t c = 0; c < 3U; ++c) sum[c] += before[n][c];
                        ++neighbours;
                    }
                if (neighbours == 0) continue;
                for (size_t c = 0; c < 3U; ++c) colours[i][c] = sum[c] / neighbours;
                known[i] = 1U;
            }
    }
    Plane tone(w, h);
    for (size_t i = 0; i < count; ++i)
        tone.Values[i] = std::clamp((Level(colours[i]) - low) / range, -0.6F, 1.15F);
    const Plane inkAmount = Blur(Enlarge(tone, true), 0.22F * kMapRedrawScale);
    const Plane insideCoverage = Coverage(insideMask), landCoverage = Coverage(landMask);

    std::vector<uint8_t> result(insideCoverage.Values.size() * 4U);
    for (size_t i = 0; i < insideCoverage.Values.size(); ++i) {
        const float t = inkAmount.Values[i];
        const float amount = t > 0.0F
            ? 0.35F * std::min(t, 1.0F) + 0.65F * SmoothStep(t, 0.28F, 0.72F) : t;
        const float land = landCoverage.Values[i];
        for (size_t c = 0; c < 3U; ++c) {
            const float colour = amount > 0.0F ? fill[c] + (ink[c] - fill[c]) * amount
                                               : fill[c] * (1.0F + 0.5F * amount);
            result[i * 4U + c] = static_cast<uint8_t>(std::lround(
                std::clamp(dark[c] + (colour - dark[c]) * land, 0.0F, 255.0F)));
        }
        result[i * 4U + 3U] = static_cast<uint8_t>(
            std::lround(insideCoverage.Values[i] * static_cast<float>(alpha)));
    }
    return result;
}

bool LooksLikeRoomMap(std::span<const uint8_t> rgba8, uint32_t width,
                      uint32_t height) noexcept {
    if (width != 128U || height != 128U) return false;
    const size_t count = static_cast<size_t>(width) * height;
    if (rgba8.size() != count * 4U) return false;
    size_t box = 0U, wall = 0U, drawn = 0U;
    for (size_t i = 0; i < count; ++i) {
        const uint8_t* pixel = &rgba8[i * 4U];
        if (pixel[3] == 0U) continue;
        if (pixel[3] > 170U) return false;
        if (pixel[3] < 48U) continue; // the box fades out at its rim
        if (pixel[3] <= 80U && std::max({pixel[0], pixel[1], pixel[2]}) <= 12U) ++box;
        else ++drawn;
        wall += IsWall(pixel) ? 1U : 0U;
    }
    return wall >= 8U && box >= 200U && wall * 2U <= drawn && drawn * 2U <= count;
}

std::vector<uint8_t> RedrawRoomMap(std::span<const uint8_t> rgba8,
                                   uint32_t width, uint32_t height) {
    if (!LooksLikeRoomMap(rgba8, width, height)) return {};
    const int w = static_cast<int>(width), h = static_cast<int>(height);
    const size_t count = static_cast<size_t>(width) * height;
    std::vector<uint8_t> wall(count), outside(count);
    for (size_t i = 0; i < count; ++i) wall[i] = IsWall(&rgba8[i * 4U]) ? 1U : 0U;
    // What can be reached from the picture's rim without crossing a wall.
    std::vector<int> open;
    const auto visit = [&](int x, int y) {
        if (x < 0 || y < 0 || x >= w || y >= h) return;
        const size_t i = static_cast<size_t>(y) * width + x;
        if (outside[i] != 0U || wall[i] != 0U) return;
        outside[i] = 1U;
        open.push_back(static_cast<int>(i));
    };
    for (int x = 0; x < w; ++x) { visit(x, 0); visit(x, h - 1); }
    for (int y = 0; y < h; ++y) { visit(0, y); visit(w - 1, y); }
    while (!open.empty()) {
        const int i = open.back();
        open.pop_back();
        visit(i % w - 1, i / w);
        visit(i % w + 1, i / w);
        visit(i % w, i / w - 1);
        visit(i % w, i / w + 1);
    }

    // Three layers: the box with the glow, the floor, the wall's line.
    const Plane empty(w, h);
    Premultiplied around{empty, empty, empty, empty}, floor = around;
    std::vector<uint8_t> aroundKnown(count), floorKnown(count);
    Plane roomMask(w, h), wallMask(w, h);
    std::array<std::vector<float>, 4> ink;
    for (size_t i = 0; i < count; ++i) {
        const uint8_t* pixel = &rgba8[i * 4U];
        const float alpha = static_cast<float>(pixel[3]) / 255.0F;
        const bool isFloor = wall[i] == 0U && outside[i] == 0U;
        aroundKnown[i] = outside[i];
        floorKnown[i] = isFloor ? 1U : 0U;
        roomMask.Values[i] = outside[i] == 0U ? 1.0F : 0.0F;
        wallMask.Values[i] = wall[i] != 0U ? 1.0F : 0.0F;
        for (size_t c = 0; c < 4U; ++c) {
            const float value = c == 3U ? alpha : static_cast<float>(pixel[c]) * alpha;
            if (outside[i] != 0U) around[c].Values[i] = value;
            if (isFloor) floor[c].Values[i] = value;
            if (wall[i] != 0U) ink[c].push_back(value);
        }
    }
    const bool hasFloor = std::find(floorKnown.begin(), floorKnown.end(), 1U) != floorKnown.end();
    Spread(around, aroundKnown, 4);
    Spread(floor, floorKnown, 4);
    const Plane room = Coverage(roomMask);
    Plane line = Blur(Enlarge(wallMask, false), 0.36F * kMapRedrawScale);
    for (float& value : line.Values) value = SmoothStep(value, 0.30F, 0.46F);
    std::array<Plane, 4> layers[2] = {{empty, empty, empty, empty}, {empty, empty, empty, empty}};
    std::array<float, 4> inkValue{};
    for (size_t c = 0; c < 4U; ++c) {
        layers[0][c] = Blur(Enlarge(around[c], false), 0.5F * kMapRedrawScale);
        layers[1][c] = Enlarge(floor[c], false);
        inkValue[c] = Percentile(ink[c], 0.5F);
    }
    std::vector<uint8_t> result(room.Values.size() * 4U);
    for (size_t i = 0; i < room.Values.size(); ++i) {
        std::array<float, 4> value{};
        const float covered = hasFloor ? room.Values[i] : 0.0F;
        for (size_t c = 0; c < 4U; ++c) {
            value[c] = layers[0][c].Values[i] + (layers[1][c].Values[i] - layers[0][c].Values[i]) * covered;
            value[c] += (inkValue[c] - value[c]) * line.Values[i];
        }
        for (size_t c = 0; c < 3U; ++c)
            result[i * 4U + c] = static_cast<uint8_t>(std::lround(
                std::clamp(value[3] > 0.001F ? value[c] / value[3] : 0.0F, 0.0F, 255.0F)));
        result[i * 4U + 3U] = static_cast<uint8_t>(std::lround(std::clamp(value[3], 0.0F, 1.0F) * 255.0F));
    }
    return result;
}

bool LooksLikeMap(std::span<const uint8_t> rgba8, uint32_t width, uint32_t height) noexcept {
    return LooksLikeAreaMap(rgba8, width, height) || LooksLikeRoomMap(rgba8, width, height);
}

std::vector<uint8_t> RedrawMap(std::span<const uint8_t> rgba8, uint32_t width, uint32_t height) {
    auto redrawn = RedrawAreaMap(rgba8, width, height);
    return redrawn.empty() ? RedrawRoomMap(rgba8, width, height) : redrawn;
}

bool LooksLikePlates(std::span<const uint8_t> rgba8, uint32_t width, uint32_t height) noexcept {
    if (width != 256U || height != 256U) return false;
    const size_t count = static_cast<size_t>(width) * height;
    if (rgba8.size() != count * 4U) return false;
    size_t solid = 0U, partial = 0U;
    for (size_t i = 0; i < count; ++i) {
        const uint8_t alpha = rgba8[i * 4U + 3U];
        solid += alpha >= 230U ? 1U : 0U;
        partial += alpha > 8U && alpha < 230U ? 1U : 0U;
    }
    if (solid * 100U < count * 88U || partial * 100U > count) return false;
    // Four plates, one under the other, with a clear line below each.
    for (uint32_t plate = 1U; plate <= 4U; ++plate)
        for (uint32_t x = 0U; x < width; ++x)
            if (rgba8[(static_cast<size_t>(plate * 64U - 1U) * width + x) * 4U + 3U] > 8U) return false;
    return true;
}

namespace {

// The ocarina's staff on the third plate: four straight lines and a clef on
// one dark colour. Enlarged they stay soft and stepped, so the lines are
// drawn again as lines, and the clef from how much of each pixel it covers.
// On a painted plate the ground stays as it is.
void RedrawStaff(std::span<const uint8_t> rgba8, uint32_t width, bool painted, std::vector<uint8_t>& result) {
    constexpr uint32_t kTop = 128U, kRows = 63U, kEnd = kTop + kRows;
    constexpr int kScale = static_cast<int>(kMapRedrawScale);
    const auto pixel = [&](uint32_t x, uint32_t y) { return &rgba8[(static_cast<size_t>(y) * width + x) * 4U]; };
    const auto distance = [](const uint8_t* a, const uint8_t* b) {
        return std::abs(a[0] - b[0]) + std::abs(a[1] - b[1]) + std::abs(a[2] - b[2]);
    };
    const uint8_t* ground = pixel(width / 2U, kTop + 8U);
    std::array<bool, 64> lines{};
    uint32_t left = width, right = 0U, count = 0U;
    const uint8_t* line = nullptr;
    for (uint32_t y = kTop + 4U; y < kEnd - 4U; ++y) {
        const uint8_t* middle = pixel(width / 2U, y);
        if (distance(middle, ground) < 60) continue;
        if (line != nullptr && distance(middle, line) > 12) return;
        line = middle;
        lines[y - kTop] = true;
        ++count;
        for (uint32_t x = 0U; x < width; ++x)
            if (distance(pixel(x, y), line) <= 12) left = std::min(left, x), right = std::max(right, x + 1U);
    }
    if (line == nullptr || count < 4U || count > 12U || left >= right) return;
    // The clef's own colour: the brightest pixel between the lines.
    const uint8_t* ink = ground;
    for (uint32_t y = kTop + 4U; y < kEnd - 4U; ++y)
        for (uint32_t x = left; x < right; ++x)
            if (!lines[y - kTop] && pixel(x, y)[0] + pixel(x, y)[1] > ink[0] + ink[1]) ink = pixel(x, y);
    if (ink[1] < line[1] + 40 || ink[1] < ground[1] + 60) return;
    const int w = static_cast<int>(right - left), h = static_cast<int>(kRows);
    Plane covered(w, h);
    uint32_t clefEnd = 0U;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const auto* at = pixel(left + static_cast<uint32_t>(x), kTop + static_cast<uint32_t>(y));
            const uint8_t* under = lines[static_cast<size_t>(y)] ? line : ground;
            covered.At(x, y) = std::clamp(static_cast<float>(at[1] - under[1]) / static_cast<float>(ink[1] - under[1]), 0.0F, 1.0F);
            if (covered.At(x, y) > 0.1F) clefEnd = std::max(clefEnd, static_cast<uint32_t>(x) + 1U);
        }
    if (clefEnd == 0U || clefEnd > 48U) return;
    const Plane around = Blur(covered, 1.3F);
    Plane contrast(w, h);
    for (size_t i = 0; i < covered.Values.size(); ++i)
        contrast.Values[i] = covered.Values[i] + 0.7F * (covered.Values[i] - around.Values[i]);
    Plane clef = Blur(Enlarge(contrast, true), 0.65F * kMapRedrawScale);
    for (float& value : clef.Values) value = SmoothStep(value, 0.36F, 0.46F);
    const size_t across = static_cast<size_t>(width) * kMapRedrawScale;
    // Two pixels past the lines' ends, where the enlarged picture is soft.
    const int spare = 2 * kScale;
    for (int y = 4 * kScale; y < (h - 4) * kScale; ++y)
        for (int x = -spare; x < clef.Width + spare; ++x) {
            const int column = static_cast<int>(left) * kScale + x;
            if (column < 0 || column >= static_cast<int>(across)) continue;
            const bool inside = x >= 0 && x < clef.Width;
            const bool onLine = inside && lines[static_cast<size_t>(y / kScale)];
            const float share = inside ? clef.At(x, y) : 0.0F;
            uint8_t* out = &result[((static_cast<size_t>(kTop) * kMapRedrawScale + static_cast<size_t>(y)) * across +
                                    static_cast<size_t>(column)) * 4U];
            const uint8_t* under = onLine ? line : painted ? out : ground;
            for (size_t c = 0; c < 3U; ++c)
                out[c] = static_cast<uint8_t>(std::lround(static_cast<float>(under[c]) + static_cast<float>(ink[c] - under[c]) * share));
        }
}

std::function<std::vector<uint8_t>()>& PaintedPlates() {
    static std::function<std::vector<uint8_t>()> source;
    return source;
}

// The arrow, the square and the arrow to the right: three native cells of 16.
constexpr uint32_t kArrowLeft = 80U, kArrowTop = 48U, kArrowCell = 16U;

} // namespace

namespace {
SheetPainter& Painter() {
    static SheetPainter painter;
    return painter;
}
bool PaintedByProgram(std::span<const uint8_t> rgba8, uint32_t width, uint32_t height) {
    return Painter().Recognises && Painter().Paint && Painter().Recognises(rgba8, width, height, 1U);
}
} // namespace

void SetSheetPainter(SheetPainter painter) { Painter() = std::move(painter); }

void PaintSheets(std::span<uint8_t> rgba8, uint32_t width, uint32_t height, uint32_t scale) {
    if (PaintArrows(rgba8, width, height, scale)) return;
    if (Painter().Recognises && Painter().Paint && Painter().Recognises(rgba8, width, height, scale)) Painter().Paint(rgba8, width, height, scale);
}

void SetPaintedPlates(std::function<std::vector<uint8_t>()> source) { PaintedPlates() = std::move(source); }

bool LooksLikeMessageParts(std::span<const uint8_t> rgba8, uint32_t width, uint32_t height, uint32_t scale) noexcept {
    if (scale == 0U || width != 256U * scale || height != 128U * scale || rgba8.size() != static_cast<size_t>(width) * height * 4U) return false;
    for (uint32_t cell = 0; cell < 3U; ++cell) {
        const uint32_t x = (kArrowLeft + cell * kArrowCell + 8U) * scale, y = (kArrowTop + 8U) * scale;
        const uint8_t* middle = &rgba8[(static_cast<size_t>(y) * width + x) * 4U];
        if (middle[3] < 200U || middle[1] < 120U || middle[1] < middle[0] + 50 || middle[1] < middle[2] + 50) return false;
    }
    return true;
}

bool PaintArrows(std::span<uint8_t> rgba8, uint32_t width, uint32_t height, uint32_t scale) {
    if (!LooksLikeMessageParts(rgba8, width, height, scale)) return false;
    // How far (x, y) lies inside each shape, in native pixels from its middle.
    const auto triangle = [](float x, float y) {
        // Pointing down: the flat side at -4.5, the tip at 5.5.
        constexpr float kSlope = 10.0F / 7.5F;
        const float side = ((5.5F - y) - std::abs(x) * kSlope) / std::sqrt(1.0F + kSlope * kSlope);
        return std::min(y + 4.5F, side);
    };
    const auto square = [](float x, float y) { return 4.6F - std::max(std::abs(x), std::abs(y)); };
    constexpr std::array<float, 3> kRim{221.0F, 184.0F, 112.0F}, kInside{196.0F, 146.0F, 66.0F};
    const float unit = 1.0F / static_cast<float>(scale);
    for (uint32_t cell = 0; cell < 3U; ++cell)
        for (uint32_t y = 0; y < kArrowCell * scale; ++y)
            for (uint32_t x = 0; x < kArrowCell * scale; ++x) {
                const float dx = (static_cast<float>(x) + 0.5F) * unit - 8.0F, dy = (static_cast<float>(y) + 0.5F) * unit - 8.0F;
                const float depth = cell == 0U ? triangle(dx, dy) : cell == 1U ? square(dx, dy) : triangle(dy, dx);
                // A thin line, a gap, and a smaller shape inside. The arrow's line is open on its flat side.
                const auto fill = [unit](float value) { return std::clamp(value / unit + 0.5F, 0.0F, 1.0F); };
                const float inside = fill(depth - 1.7F);
                const float along = cell == 0U ? dy : dx;
                const float line = fill(depth) * (1.0F - fill(depth - 0.8F)) * (cell == 1U ? 1.0F : fill(along + 3.7F));
                const float cover = std::max(line, inside);
                auto* out = &rgba8[(static_cast<size_t>(kArrowTop * scale + y) * width + (kArrowLeft + cell * kArrowCell) * scale + x) * 4U];
                for (size_t c = 0; c < 3U; ++c) out[c] = static_cast<uint8_t>(std::lround(kRim[c] + (kInside[c] - kRim[c]) * inside));
                out[3] = static_cast<uint8_t>(std::lround(cover * 255.0F));
            }
    return true;
}

std::vector<uint8_t> RedrawPlates(std::span<const uint8_t> rgba8, uint32_t width, uint32_t height) {
    if (!LooksLikePlates(rgba8, width, height)) return {};
    if (PaintedPlates()) {
        auto painted = PaintedPlates()();
        if (painted.size() == rgba8.size() * kMapRedrawScale * kMapRedrawScale) {
            RedrawStaff(rgba8, width, true, painted);
            return painted;
        }
    }
    const int w = static_cast<int>(width), h = static_cast<int>(height);
    const size_t count = static_cast<size_t>(width) * height;
    const Plane empty(w, h);
    Premultiplied colours{empty, empty, empty, empty};
    std::vector<uint8_t> known(count);
    Plane mask(w, h);
    for (size_t i = 0; i < count; ++i) {
        known[i] = rgba8[i * 4U + 3U] >= 128U ? 1U : 0U;
        mask.Values[i] = known[i];
        for (size_t c = 0; c < 3U; ++c) colours[c].Values[i] = known[i] != 0U ? rgba8[i * 4U + c] : 0.0F;
    }
    Spread(colours, known, 6);
    // The first and the last plate have round corners, the torn wood and the
    // staff's box between them keep theirs.
    const Plane large = Enlarge(mask, false);
    Plane coverage = Blur(large, 0.7F * kMapRedrawScale);
    const Plane round = Blur(large, 1.7F * kMapRedrawScale);
    const size_t band = coverage.Values.size() / 4U;
    std::copy_n(round.Values.begin(), band, coverage.Values.begin());
    std::copy_n(round.Values.end() - static_cast<std::ptrdiff_t>(band), band,
                coverage.Values.end() - static_cast<std::ptrdiff_t>(band));
    // That wide a blur closes the clear line below a plate: keep it clear.
    const size_t line = static_cast<size_t>(width) * kMapRedrawScale * kMapRedrawScale;
    for (size_t plate = 1U; plate <= 4U; ++plate)
        std::fill_n(coverage.Values.begin() + static_cast<std::ptrdiff_t>((plate * 64U - 1U) * line), line, 0.0F);
    std::vector<uint8_t> result(coverage.Values.size() * 4U);
    for (size_t c = 0; c < 3U; ++c) {
        const Plane colour = Enlarge(colours[c], true);
        for (size_t i = 0; i < colour.Values.size(); ++i)
            result[i * 4U + c] = static_cast<uint8_t>(std::lround(std::clamp(colour.Values[i], 0.0F, 255.0F)));
    }
    for (size_t i = 0; i < coverage.Values.size(); ++i)
        result[i * 4U + 3U] = static_cast<uint8_t>(
            std::lround(SmoothStep(coverage.Values[i], 0.44F, 0.56F) * 255.0F));
    RedrawStaff(rgba8, width, false, result);
    return result;
}

bool LooksLikeLettering(std::span<const uint8_t> rgba8, uint32_t width, uint32_t height) noexcept {
    if (width != 256U || (height != 32U && height != 64U)) return false;
    const size_t count = static_cast<size_t>(width) * height;
    if (rgba8.size() != count * 4U) return false;
    size_t drawn = 0U, light = 0U, black = 0U, rim = 0U, darkRim = 0U;
    for (uint32_t y = 0; y < height; ++y)
        for (uint32_t x = 0; x < width; ++x) {
            const uint8_t* pixel = &rgba8[(static_cast<size_t>(y) * width + x) * 4U];
            if (pixel[0] != pixel[1] || pixel[1] != pixel[2]) return false;
            if (pixel[3] < 24U) continue;
            ++drawn;
            light += pixel[0] >= 180U ? 1U : 0U;
            black += pixel[0] <= 40U ? 1U : 0U;
            const auto clear = [&](int dx, int dy) {
                const int nx = static_cast<int>(x) + dx, ny = static_cast<int>(y) + dy;
                return nx >= 0 && ny >= 0 && nx < static_cast<int>(width) && ny < static_cast<int>(height) &&
                       pixel[(dy * static_cast<int>(width) + dx) * 4 + 3] < 24U;
            };
            if (clear(-1, 0) || clear(1, 0) || clear(0, -1) || clear(0, 1)) {
                ++rim;
                darkRim += pixel[0] <= 60U ? 1U : 0U;
            }
        }
    return drawn * 40U >= count && drawn * 10U <= count * 8U && light * 8U >= drawn &&
           black * 5U >= drawn && rim >= 40U && darkRim * 10U >= rim * 9U;
}

std::vector<uint8_t> RedrawLettering(std::span<const uint8_t> rgba8, uint32_t width, uint32_t height) {
    if (!LooksLikeLettering(rgba8, width, height)) return {};
    const int w = static_cast<int>(width), h = static_cast<int>(height);
    const size_t count = static_cast<size_t>(width) * height;
    uint8_t brightest = 0U, densest = 0U;
    for (size_t i = 0; i < count; ++i) {
        if (rgba8[i * 4U + 3U] < 128U) continue;
        brightest = std::max(brightest, rgba8[i * 4U]);
        densest = std::max(densest, rgba8[i * 4U + 3U]);
    }
    if (brightest == 0U) return {};
    Plane ink(w, h), body(w, h);
    for (size_t i = 0; i < count; ++i) {
        body.Values[i] = std::min(static_cast<float>(rgba8[i * 4U + 3U]) / densest, 1.0F);
        ink.Values[i] = body.Values[i] * std::min(static_cast<float>(rgba8[i * 4U]) / brightest, 1.0F);
    }
    // The letters' grey rims hold where their edges ran between the pixels.
    // Thin strokes never reach full ink: they are measured against what is
    // around them.
    const auto redraw = [](const Plane& source, float local, float low, float high) {
        const Plane around = Blur(source, 1.3F);
        Plane contrast(source.Width, source.Height);
        for (size_t i = 0; i < source.Values.size(); ++i)
            contrast.Values[i] = source.Values[i] + local * (source.Values[i] - around.Values[i]);
        Plane result = Blur(Enlarge(contrast, true), 0.34F * kMapRedrawScale);
        for (float& value : result.Values) value = SmoothStep(value, low, high);
        return result;
    };
    const Plane letters = redraw(ink, 0.55F, 0.36F, 0.60F);
    const Plane outline = redraw(body, 0.0F, 0.36F, 0.76F);
    std::vector<uint8_t> result(letters.Values.size() * 4U);
    for (size_t i = 0; i < letters.Values.size(); ++i) {
        const float covered = std::max(outline.Values[i], letters.Values[i]);
        const auto grey = static_cast<uint8_t>(std::lround(
            covered > 0.001F ? brightest * letters.Values[i] / covered : 0.0F));
        for (size_t c = 0; c < 3U; ++c) result[i * 4U + c] = grey;
        result[i * 4U + 3U] = static_cast<uint8_t>(std::lround(covered * densest));
    }
    return result;
}

namespace {
// A sheet enlarged, then painted over.
std::vector<uint8_t> RedrawSheet(std::span<const uint8_t> rgba8, uint32_t width, uint32_t height) {
    const Plane empty(static_cast<int>(width), static_cast<int>(height));
    Premultiplied native{empty, empty, empty, empty};
    for (size_t i = 0; i < empty.Values.size(); ++i) {
        const float alpha = rgba8[i * 4U + 3U] / 255.0F;
        for (size_t c = 0; c < 3U; ++c) native[c].Values[i] = rgba8[i * 4U + c] * alpha;
        native[3].Values[i] = alpha;
    }
    const std::array<Plane, 4> large{Enlarge(native[0], true), Enlarge(native[1], true), Enlarge(native[2], true), Enlarge(native[3], true)};
    std::vector<uint8_t> result(large[0].Values.size() * 4U);
    for (size_t i = 0; i < large[0].Values.size(); ++i) {
        const float alpha = std::clamp(large[3].Values[i], 0.0F, 1.0F);
        for (size_t c = 0; c < 3U; ++c)
            result[i * 4U + c] = alpha > 0.0F ? static_cast<uint8_t>(std::lround(std::clamp(large[c].Values[i] / alpha, 0.0F, 255.0F))) : 0U;
        result[i * 4U + 3U] = static_cast<uint8_t>(std::lround(alpha * 255.0F));
    }
    // Recognised in the native picture; the enlarged one has the same cells.
    PaintSheets(result, width * kMapRedrawScale, height * kMapRedrawScale, kMapRedrawScale);
    return result;
}
} // namespace

namespace {
SheetLibrary& Library() {
    static SheetLibrary library;
    return library;
}
} // namespace

void SetSheetLibrary(SheetLibrary library) { Library() = std::move(library); }

uint32_t FindSheet(std::span<const uint8_t> native, uint32_t width, uint32_t height) {
    return Library().Find ? Library().Find(native, width, height) : 0U;
}

std::span<const uint8_t> SheetOriginal(uint32_t sheet) {
    return sheet != 0U && Library().Original ? Library().Original(sheet) : std::span<const uint8_t>{};
}

uint32_t SheetScale(uint32_t width, uint32_t height) noexcept {
    return static_cast<uint64_t>(width) * height <= 512U * 256U ? 8U : 4U;
}

std::vector<uint8_t> RedrawKnownSheet(uint32_t sheet, std::span<const uint8_t> rgba8, uint32_t width, uint32_t height) {
    const auto scale = SheetScale(width, height);
    auto result = Library().Ready ? Library().Ready(sheet) : std::vector<uint8_t>{};
    if (result.size() == rgba8.size() * scale * scale) return result;
    result = EnlargeSharp(rgba8, width, height, scale);
    if (!result.empty() && Library().Finish) Library().Finish(sheet, rgba8, result, scale);
    return result;
}

std::vector<uint8_t> EnlargeSharp(std::span<const uint8_t> rgba8, uint32_t width, uint32_t height, uint32_t scale) {
    if (scale == 0U || width == 0U || height == 0U || rgba8.size() != static_cast<size_t>(width) * height * 4U) return {};
    using Pixel = std::array<float, 4>;
    const int w = static_cast<int>(width), h = static_cast<int>(height), s = static_cast<int>(scale);
    // Colour times alpha, and alpha, all of 255.
    std::vector<Pixel> native(static_cast<size_t>(width) * height);
    for (size_t i = 0; i < native.size(); ++i) {
        const float alpha = rgba8[i * 4U + 3U] / 255.0F;
        native[i] = {rgba8[i * 4U] * alpha, rgba8[i * 4U + 1U] * alpha, rgba8[i * 4U + 2U] * alpha, alpha * 255.0F};
    }
    const auto at = [w, h](const std::vector<Pixel>& picture, int x, int y) -> const Pixel& {
        return picture[static_cast<size_t>(std::clamp(y, 0, h - 1)) * w + std::clamp(x, 0, w - 1)];
    };
    const auto soften = [&](const std::vector<Pixel>& picture, float sigma) {
        std::array<float, 5> weights{};
        float sum = 0.0F;
        for (int i = -2; i <= 2; ++i) sum += weights[i + 2] = std::exp(-static_cast<float>(i * i) / (2.0F * sigma * sigma));
        std::vector<Pixel> across(picture.size()), result(picture.size());
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                for (int i = -2; i <= 2; ++i)
                    for (size_t c = 0; c < 4U; ++c) across[static_cast<size_t>(y) * w + x][c] += at(picture, x + i, y)[c] * weights[i + 2] / sum;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                for (int i = -2; i <= 2; ++i)
                    for (size_t c = 0; c < 4U; ++c) result[static_cast<size_t>(y) * w + x][c] += at(across, x, y + i)[c] * weights[i + 2] / sum;
        return result;
    };
    // The darkest and the lightest value next to each pixel: what an edge
    // through it runs between.
    std::vector<Pixel> low(native.size()), high(native.size());
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            Pixel least = at(native, x, y), most = least;
            for (int j = -1; j <= 1; ++j)
                for (int i = -1; i <= 1; ++i)
                    for (size_t c = 0; c < 4U; ++c) {
                        least[c] = std::min(least[c], at(native, x + i, y + j)[c]);
                        most[c] = std::max(most[c], at(native, x + i, y + j)[c]);
                    }
            low[static_cast<size_t>(y) * w + x] = least;
            high[static_cast<size_t>(y) * w + x] = most;
        }
    low = soften(low, 0.6F);
    high = soften(high, 0.6F);
    const auto shape = soften(native, 0.5F);
    // Along the rows first, then row by row downwards.
    const auto weights = [s](int index, bool cubic, int& first) {
        const float position = (static_cast<float>(index) + 0.5F) / static_cast<float>(s) - 0.5F;
        first = static_cast<int>(std::floor(position));
        return Weights(position - static_cast<float>(first), cubic);
    };
    const int wide = w * s, tall = h * s;
    const auto widen = [&](const std::vector<Pixel>& picture, bool cubic) {
        std::vector<Pixel> result(static_cast<size_t>(wide) * h);
        for (int x = 0; x < wide; ++x) {
            int first = 0;
            const auto share = weights(x, cubic, first);
            for (int y = 0; y < h; ++y)
                for (int i = 0; i < 4; ++i)
                    if (share[i] != 0.0F)
                        for (size_t c = 0; c < 4U; ++c)
                            result[static_cast<size_t>(y) * wide + x][c] += share[i] * at(picture, first - 1 + i, y)[c];
        }
        return result;
    };
    std::array<std::vector<Pixel>, 4> rows;
    {
        auto lows = std::async(std::launch::async, [&] { return widen(low, false); });
        auto highs = std::async(std::launch::async, [&] { return widen(high, false); });
        auto shapes = std::async(std::launch::async, [&] { return widen(shape, true); });
        rows[3] = widen(native, true);
        rows[0] = lows.get(), rows[1] = highs.get(), rows[2] = shapes.get();
    }
    std::vector<uint8_t> result(static_cast<size_t>(wide) * tall * 4U);
    const auto draw = [&](int from, int to) {
    std::array<std::vector<Pixel>, 4> line;
    for (int y = from; y < to; ++y) {
        for (size_t kind = 0; kind < 4U; ++kind) {
            int first = 0;
            const auto share = weights(y, kind >= 2U, first);
            line[kind].assign(static_cast<size_t>(wide), Pixel{});
            for (int j = 0; j < 4; ++j) {
                if (share[j] == 0.0F) continue;
                const Pixel* row = &rows[kind][static_cast<size_t>(std::clamp(first - 1 + j, 0, h - 1)) * wide];
                for (int x = 0; x < wide; ++x)
                    for (size_t c = 0; c < 4U; ++c) line[kind][x][c] += share[j] * row[x][c];
            }
        }
        for (int x = 0; x < wide; ++x) {
            const Pixel &least = line[0][x], &most = line[1][x], &middle = line[2][x], &plain = line[3][x];
            float contrast = 0.0F;
            for (size_t c = 0; c < 4U; ++c) contrast = std::max(contrast, most[c] - least[c]);
            const float sharp = std::clamp((contrast - 18.0F) / 50.0F, 0.0F, 1.0F);
            Pixel value{};
            for (size_t c = 0; c < 4U; ++c) {
                const float range = std::max(most[c] - least[c], 1.0F);
                const float edge = least[c] + range * SmoothStep((middle[c] - least[c]) / range, 0.3F, 0.7F);
                value[c] = std::clamp(edge * sharp + plain[c] * (1.0F - sharp), 0.0F, 255.0F);
            }
            uint8_t* out = &result[(static_cast<size_t>(y) * wide + x) * 4U];
            for (size_t c = 0; c < 3U; ++c)
                out[c] = value[3] > 0.0F ? static_cast<uint8_t>(std::lround(std::min(value[c] * 255.0F / value[3], 255.0F))) : 0U;
            out[3] = static_cast<uint8_t>(std::lround(value[3]));
        }
    }
    };
    // A screen waits for these: half of the processor, eight threads at most.
    const int hands = std::clamp(static_cast<int>(std::thread::hardware_concurrency()) / 2, 1, 8);
    std::vector<std::future<void>> parts;
    for (int hand = 1; hand < hands; ++hand)
        parts.push_back(std::async(std::launch::async, draw, tall * hand / hands, tall * (hand + 1) / hands));
    draw(0, tall / hands);
    for (auto& part : parts) part.get();
    return result;
}

bool LooksRedrawable(std::span<const uint8_t> rgba8, uint32_t width, uint32_t height) noexcept {
    return LooksLikeMap(rgba8, width, height) || LooksLikePlates(rgba8, width, height) ||
           LooksLikeLettering(rgba8, width, height) || LooksLikeMessageParts(rgba8, width, height, 1U) ||
           PaintedByProgram(rgba8, width, height);
}

std::vector<uint8_t> RedrawPicture(std::span<const uint8_t> rgba8, uint32_t width, uint32_t height) {
    if (LooksLikePlates(rgba8, width, height)) return RedrawPlates(rgba8, width, height);
    if (LooksLikeLettering(rgba8, width, height)) return RedrawLettering(rgba8, width, height);
    if (LooksLikeMessageParts(rgba8, width, height, 1U) || PaintedByProgram(rgba8, width, height)) return RedrawSheet(rgba8, width, height);
    return RedrawMap(rgba8, width, height);
}

bool SmoothDarkFrames(std::span<uint8_t> rgba8, uint32_t width, uint32_t height, uint32_t scale) {
    const size_t count = static_cast<size_t>(width) * height;
    if (scale < 4U || rgba8.size() != count * 4U || count == 0U) return false;
    const int w = static_cast<int>(width), h = static_cast<int>(height), s = static_cast<int>(scale);
    const auto isDark = [&](size_t i) {
        return std::max({rgba8[i * 4U], rgba8[i * 4U + 1U], rgba8[i * 4U + 2U]}) <= 24U;
    };
    // The frames' one alpha: by far the most common one among the dark pixels.
    std::array<size_t, 256> histogram{};
    for (size_t i = 0; i < count; ++i)
        if (isDark(i)) ++histogram[rgba8[i * 4U + 3U]];
    size_t alpha = 0U;
    for (size_t value = 64U; value <= 232U; ++value)
        if (alpha == 0U || histogram[value] > histogram[alpha]) alpha = value;
    if (histogram[alpha] * 400U < count) return false;

    // Frame pixels: a square of about one native pixel fits around them. That
    // leaves out the soft rims of letters, which pass through the same alpha.
    constexpr float kUnknown = -1.0F;
    std::vector<uint32_t> sums((static_cast<size_t>(w) + 1U) * (static_cast<size_t>(h) + 1U));
    const auto sum = [&](int x, int y) -> uint32_t& { return sums[static_cast<size_t>(y) * (w + 1) + x]; };
    for (int y = 0; y < h; ++y) {
        uint32_t line = 0U;
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y) * w + x;
            const int a = rgba8[i * 4U + 3U];
            line += isDark(i) && std::abs(a - static_cast<int>(alpha)) <= 14 ? 1U : 0U;
            sum(x + 1, y + 1) = sum(x + 1, y) + line;
        }
    }
    std::vector<uint8_t> core(count), near(count);
    const int half = s / 2 - 1;
    int top = h, bottom = -1;
    for (int y = half; y + half < h; ++y)
        for (int x = half; x + half < w; ++x) {
            const auto full = static_cast<uint32_t>((2 * half + 1) * (2 * half + 1));
            if (sum(x + half + 1, y + half + 1) - sum(x - half, y + half + 1) - sum(x + half + 1, y - half) +
                    sum(x - half, y - half) != full) continue;
            core[static_cast<size_t>(y) * w + x] = 1U;
            top = std::min(top, y);
            bottom = std::max(bottom, y);
        }
    if (bottom < top) return false;
    top = std::max(top - 4 * s, 0);
    bottom = std::min(bottom + 4 * s, h - 1);
    const int rows = bottom - top + 1;
    // Spreads a mask by `reach` pixels, along the rows and then the columns.
    const auto grow = [&](const std::vector<uint8_t>& from, std::vector<uint8_t>& to, int reach) {
        std::vector<uint8_t> across(count);
        for (int y = top; y <= bottom; ++y) {
            int last = -1 - 2 * reach;
            const size_t row = static_cast<size_t>(y) * w;
            for (int x = 0; x < w; ++x) { if (from[row + x]) last = x; across[row + x] = x - last <= reach; }
            last = w + 2 * reach;
            for (int x = w - 1; x >= 0; --x) { if (from[row + x]) last = x; across[row + x] |= last - x <= reach; }
        }
        std::vector<int> last(static_cast<size_t>(w), -1 - 2 * reach - h);
        for (int y = top; y <= bottom; ++y)
            for (int x = 0; x < w; ++x) {
                const size_t i = static_cast<size_t>(y) * w + x;
                if (across[i]) last[x] = y;
                to[i] = y - last[x] <= reach;
            }
        std::fill(last.begin(), last.end(), 2 * h + 2 * reach);
        for (int y = bottom; y >= top; --y)
            for (int x = 0; x < w; ++x) {
                const size_t i = static_cast<size_t>(y) * w + x;
                if (across[i]) last[x] = y;
                to[i] |= last[x] - y <= reach;
            }
    };
    std::vector<uint8_t> frame(count);
    grow(core, frame, half + s + s / 2);
    grow(core, near, half + s + s / 2);
    // Anything else drawn beside a frame has no say in where its rim runs.
    Plane mask(w, rows), weight(w, rows);
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y + top) * w + x;
            const uint8_t a = rgba8[i * 4U + 3U];
            float value = kUnknown;
            if (a <= 4U) value = 0.0F;
            else if (isDark(i) && a <= alpha + 14U) value = frame[i] ? std::min(static_cast<float>(a) / alpha, 1.0F) : 0.0F;
            weight.At(x, y) = value == kUnknown ? 0.0F : 1.0F;
            mask.At(x, y) = value == kUnknown ? 0.0F : value;
        }
    // Three running means come close to a Gaussian and cost the same at any width.
    const auto soften = [&](Plane& plane) {
        const int radius = std::max(1, (s * 7 + 5) / 10);
        const float share = 1.0F / static_cast<float>(2 * radius + 1);
        std::vector<float> line(static_cast<size_t>(std::max(w, rows)));
        for (int pass = 0; pass < 3; ++pass) {
            for (int y = 0; y < rows; ++y) {
                float running = 0.0F;
                for (int x = -radius; x <= radius; ++x) running += plane.At(std::clamp(x, 0, w - 1), y);
                for (int x = 0; x < w; ++x) {
                    line[x] = running * share;
                    running += plane.At(std::min(x + radius + 1, w - 1), y) - plane.At(std::max(x - radius, 0), y);
                }
                std::copy_n(line.begin(), w, plane.Values.begin() + static_cast<std::ptrdiff_t>(y) * w);
            }
            // All columns at once, row by row, as the memory lies.
            Plane next(w, rows);
            std::vector<float> running(static_cast<size_t>(w));
            for (int y = -radius; y <= radius; ++y)
                for (int x = 0; x < w; ++x) running[x] += plane.At(x, std::clamp(y, 0, rows - 1));
            for (int y = 0; y < rows; ++y) {
                const int enter = std::min(y + radius + 1, rows - 1), leave = std::max(y - radius, 0);
                for (int x = 0; x < w; ++x) {
                    next.At(x, y) = running[x] * share;
                    running[x] += plane.At(x, enter) - plane.At(x, leave);
                }
            }
            plane = std::move(next);
        }
    };
    std::vector<uint8_t> oldAlpha(count), oldDark(count);
    for (size_t i = 0; i < count; ++i) {
        oldAlpha[i] = rgba8[i * 4U + 3U];
        oldDark[i] = isDark(i) ? 1U : 0U;
    }
    soften(mask);
    soften(weight);
    // Two frames beside each other stay apart: the pixels of a narrow gap keep
    // their alpha.
    const auto isFrame = [&](int x, int y) {
        if (x < 0 || y < top || x >= w || y > bottom) return false;
        const size_t i = static_cast<size_t>(y) * w + x;
        return frame[i] != 0U && oldAlpha[i] * 2U >= alpha && oldDark[i] != 0U;
    };
    const auto inGap = [&](int x, int y) {
        for (const auto& [dx, dy] : {std::pair{1, 0}, std::pair{0, 1}}) {
            int before = 1, after = 1;
            while (before <= 2 * s && !isFrame(x - dx * before, y - dy * before)) ++before;
            while (before + after <= 2 * s && !isFrame(x + dx * after, y + dy * after)) ++after;
            if (before + after <= 2 * s) return true;
        }
        return false;
    };
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < w; ++x) {
            const size_t i = static_cast<size_t>(y + top) * w + x;
            if (near[i] == 0U || (core[i] != 0U && weight.At(x, y) < 0.999F)) continue;
            const uint8_t a = rgba8[i * 4U + 3U];
            const bool clear = a <= 4U;
            if (!clear && !(isDark(i) && a <= alpha + 14U)) continue;
            if (a * 2U < alpha && inGap(x, y + top)) continue;
            const float covered = SmoothStep(mask.At(x, y) / std::max(weight.At(x, y), 0.001F), 0.40F, 0.60F);
            rgba8[i * 4U + 3U] = static_cast<uint8_t>(std::lround(covered * static_cast<float>(alpha)));
            if (clear) std::fill_n(&rgba8[i * 4U], 3U, uint8_t{0});
        }
    return true;
}

} // namespace Oot3d::Renderer
