#include "oot3d/renderer/map_texture_redraw.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <vector>

namespace {

using namespace Oot3d::Renderer;
using Pixel = std::array<uint8_t, 4>;

constexpr uint32_t kSize = 128U;
constexpr Pixel kClear{255, 255, 255, 0};

struct Picture {
    std::vector<uint8_t> Pixels = std::vector<uint8_t>(kSize * kSize * 4U);
    explicit Picture(const Pixel& ground = kClear) { Fill(0U, 0U, kSize, kSize, ground); }
    void Fill(uint32_t left, uint32_t top, uint32_t right, uint32_t bottom, const Pixel& pixel) {
        for (uint32_t y = top; y < bottom; ++y)
            for (uint32_t x = left; x < right; ++x)
                for (size_t c = 0; c < 4U; ++c) Pixels[(y * kSize + x) * 4U + c] = pixel[c];
    }
};

Pixel At(const std::vector<uint8_t>& pixels, uint32_t x, uint32_t y) {
    const size_t i = (static_cast<size_t>(y) * kSize * kMapRedrawScale + x) * 4U;
    return {pixels[i], pixels[i + 1U], pixels[i + 2U], pixels[i + 3U]};
}

// A field: black border, light coast, green land, one see-through alpha.
Picture Field() {
    Picture picture;
    picture.Fill(20, 20, 100, 90, {0, 0, 0, 119});
    picture.Fill(23, 23, 97, 87, {150, 220, 200, 119});
    picture.Fill(25, 25, 95, 85, {30, 140, 115, 119});
    return picture;
}

// A dungeon room: black box, glow, one light wall line, flat floor.
Picture Room() {
    Picture picture;
    picture.Fill(30, 30, 90, 80, {0, 0, 0, 68});
    picture.Fill(49, 44, 71, 66, {68, 119, 102, 119});
    picture.Fill(50, 45, 70, 65, {170, 170, 170, 153});
    picture.Fill(51, 46, 69, 64, {17, 68, 51, 85});
    return picture;
}

TEST(MapTextureRedraw, RecognizesOnlyItsOwnKind) {
    EXPECT_TRUE(LooksLikeAreaMap(Field().Pixels, kSize, kSize));
    EXPECT_FALSE(LooksLikeRoomMap(Field().Pixels, kSize, kSize));
    EXPECT_TRUE(LooksLikeRoomMap(Room().Pixels, kSize, kSize));
    EXPECT_FALSE(LooksLikeAreaMap(Room().Pixels, kSize, kSize));
}

TEST(MapTextureRedraw, LeavesOtherPicturesAlone) {
    Picture opaque({90, 160, 120, 255});
    Picture icon;
    icon.Fill(30, 30, 90, 90, {200, 170, 60, 255});
    for (const auto* picture : {&opaque, &icon}) {
        EXPECT_FALSE(LooksLikeMap(picture->Pixels, kSize, kSize));
        EXPECT_TRUE(RedrawMap(picture->Pixels, kSize, kSize).empty());
    }
    EXPECT_FALSE(LooksLikeMap(Picture().Pixels, kSize, kSize));
    EXPECT_FALSE(LooksLikeMap(Field().Pixels, kSize, kSize * 2U)); // size and pixels disagree
    EXPECT_FALSE(LooksLikeMap({}, 0U, 0U));
}

TEST(MapTextureRedraw, KeepsPlaceAndColoursOfAField) {
    const auto redrawn = RedrawMap(Field().Pixels, kSize, kSize);
    ASSERT_EQ(redrawn.size(), Field().Pixels.size() * kMapRedrawScale * kMapRedrawScale);
    EXPECT_EQ(At(redrawn, 5U * kMapRedrawScale, 5U * kMapRedrawScale)[3], 0U);
    const auto land = At(redrawn, 60U * kMapRedrawScale, 55U * kMapRedrawScale);
    EXPECT_NEAR(land[0], 30, 3);
    EXPECT_NEAR(land[1], 140, 3);
    EXPECT_NEAR(land[2], 115, 3);
    EXPECT_EQ(land[3], 119U);
}

TEST(MapTextureRedraw, KeepsFloorWallAndBoxOfARoom) {
    const auto redrawn = RedrawMap(Room().Pixels, kSize, kSize);
    ASSERT_FALSE(redrawn.empty());
    const auto floor = At(redrawn, 60U * kMapRedrawScale, 55U * kMapRedrawScale);
    EXPECT_NEAR(floor[1], 68, 3);
    EXPECT_NEAR(floor[3], 85, 2);
    const auto wall = At(redrawn, 60U * kMapRedrawScale, 45U * kMapRedrawScale + kMapRedrawScale / 2U);
    EXPECT_NEAR(wall[0], 170, 8);
    EXPECT_NEAR(wall[3], 153, 8);
    const auto box = At(redrawn, 35U * kMapRedrawScale, 35U * kMapRedrawScale);
    EXPECT_NEAR(box[0], 0, 2);
    EXPECT_NEAR(box[3], 68, 2);
    EXPECT_EQ(At(redrawn, 5U * kMapRedrawScale, 5U * kMapRedrawScale)[3], 0U);
}

struct Sheet {
    uint32_t Width, Height;
    std::vector<uint8_t> Pixels;
    Sheet(uint32_t width, uint32_t height)
        : Width(width), Height(height), Pixels(static_cast<size_t>(width) * height * 4U) {}
    void Fill(uint32_t left, uint32_t top, uint32_t right, uint32_t bottom, uint8_t grey, uint8_t alpha) {
        for (uint32_t y = top; y < bottom; ++y)
            for (uint32_t x = left; x < right; ++x) {
                uint8_t* pixel = &Pixels[(static_cast<size_t>(y) * Width + x) * 4U];
                pixel[0] = pixel[1] = pixel[2] = grey;
                pixel[3] = alpha;
            }
    }
};

// Four message boxes with a stepped corner, a clear line below each.
Sheet Plates() {
    Sheet sheet(256U, 256U);
    for (uint32_t plate = 0; plate < 4U; ++plate) {
        const uint32_t top = plate * 64U;
        sheet.Fill(0, top, 256, top + 63U, 25, 255);
        for (uint32_t step = 0; step < 6U; ++step) sheet.Fill(0, top + step, 6U - step, top + step + 1U, 0, 0);
    }
    return sheet;
}

// Light strokes with a black outline.
Sheet Lettering() {
    Sheet sheet(256U, 32U);
    for (uint32_t x = 40; x < 200; x += 16U) {
        sheet.Fill(x, 6, x + 9U, 26, 0, 255);
        sheet.Fill(x + 2U, 8, x + 7U, 24, 220, 255);
    }
    return sheet;
}

std::array<uint8_t, 2> GreyAt(const std::vector<uint8_t>& pixels, uint32_t width, uint32_t x, uint32_t y) {
    const size_t i = (static_cast<size_t>(y) * width * kMapRedrawScale + x) * 4U;
    return {pixels[i], pixels[i + 3U]};
}

TEST(MapTextureRedraw, RedrawsMessageBoxes) {
    const auto sheet = Plates();
    ASSERT_TRUE(LooksLikePlates(sheet.Pixels, 256U, 256U));
    EXPECT_FALSE(LooksLikeLettering(sheet.Pixels, 256U, 256U));
    const auto redrawn = RedrawPicture(sheet.Pixels, 256U, 256U);
    ASSERT_EQ(redrawn.size(), sheet.Pixels.size() * kMapRedrawScale * kMapRedrawScale);
    const auto middle = GreyAt(redrawn, 256U, 128U * kMapRedrawScale, 32U * kMapRedrawScale);
    EXPECT_NEAR(middle[0], 25, 2);
    EXPECT_EQ(middle[1], 255U);
    EXPECT_EQ(GreyAt(redrawn, 256U, 2U, 2U)[1], 0U);
    // The boxes do not grow into each other.
    EXPECT_LT(GreyAt(redrawn, 256U, 128U * kMapRedrawScale, 63U * kMapRedrawScale + 4U)[1], 128U);
}

// The ocarina's staff on the third box: the lines stay lines, the clef solid.
TEST(MapTextureRedraw, RedrawsTheStaff) {
    auto sheet = Plates();
    const auto put = [&](uint32_t left, uint32_t top, uint32_t right, uint32_t bottom, std::array<uint8_t, 3> colour) {
        for (uint32_t y = top; y < bottom; ++y)
            for (uint32_t x = left; x < right; ++x)
                for (uint32_t c = 0; c < 3U; ++c) sheet.Pixels[(static_cast<size_t>(y) * 256U + x) * 4U + c] = colour[c];
    };
    put(6, 128, 256, 191, {17, 0, 0});
    for (const uint32_t y : {158U, 165U, 172U, 179U}) put(40, y, 216, y + 2U, {221, 68, 34});
    put(48, 154, 53, 184, {255, 136, 0});
    ASSERT_TRUE(LooksLikePlates(sheet.Pixels, 256U, 256U));
    const auto redrawn = RedrawPicture(sheet.Pixels, 256U, 256U);
    const auto green = [&](uint32_t x, uint32_t y) {
        return redrawn[(static_cast<size_t>(y) * 256U * kMapRedrawScale + x) * 4U + 1U];
    };
    constexpr uint32_t kColumn = 120U * kMapRedrawScale;
    EXPECT_EQ(green(kColumn, 158U * kMapRedrawScale - 1U), 0U);
    EXPECT_EQ(green(kColumn, 158U * kMapRedrawScale), 68U);
    EXPECT_EQ(green(kColumn, 160U * kMapRedrawScale - 1U), 68U);
    EXPECT_EQ(green(kColumn, 160U * kMapRedrawScale), 0U);
    EXPECT_EQ(green(216U * kMapRedrawScale - 1U, 166U * kMapRedrawScale), 68U);
    EXPECT_EQ(green(216U * kMapRedrawScale, 166U * kMapRedrawScale), 0U);
    EXPECT_GE(green(50U * kMapRedrawScale + 4U, 162U * kMapRedrawScale), 134U);
    EXPECT_GE(green(50U * kMapRedrawScale + 4U, 166U * kMapRedrawScale), 134U);
}

// A painted sheet takes the plates' place and keeps the staff of the game.
TEST(MapTextureRedraw, UsesPaintedPlates) {
    auto sheet = Plates();
    const auto put = [&](uint32_t top, uint32_t bottom, std::array<uint8_t, 3> colour) {
        for (uint32_t y = top; y < bottom; ++y)
            for (uint32_t x = 40; x < 216; ++x)
                for (uint32_t c = 0; c < 3U; ++c) sheet.Pixels[(static_cast<size_t>(y) * 256U + x) * 4U + c] = colour[c];
    };
    put(128, 191, {17, 0, 0});
    for (const uint32_t y : {158U, 165U, 172U, 179U}) put(y, y + 2U, {221, 68, 34});
    for (uint32_t y = 154; y < 184; ++y)
        for (uint32_t x = 48; x < 53; ++x) sheet.Pixels[(static_cast<size_t>(y) * 256U + x) * 4U + 1U] = 136U;
    const size_t bytes = sheet.Pixels.size() * kMapRedrawScale * kMapRedrawScale;
    SetPaintedPlates([bytes] { return std::vector<uint8_t>(bytes, 77U); });
    const auto painted = RedrawPicture(sheet.Pixels, 256U, 256U);
    SetPaintedPlates([] { return std::vector<uint8_t>(16U, 77U); }); // of a wrong size
    const auto enlarged = RedrawPicture(sheet.Pixels, 256U, 256U);
    SetPaintedPlates({});
    ASSERT_EQ(painted.size(), bytes);
    EXPECT_EQ(GreyAt(painted, 256U, 900U, 200U)[0], 77U);
    EXPECT_EQ(GreyAt(painted, 256U, 120U * kMapRedrawScale, 150U * kMapRedrawScale)[0], 77U);
    EXPECT_EQ(GreyAt(painted, 256U, 120U * kMapRedrawScale, 166U * kMapRedrawScale)[0], 221U);
    ASSERT_EQ(enlarged.size(), bytes);
    EXPECT_NE(GreyAt(enlarged, 256U, 900U, 200U)[0], 77U);
}

TEST(MapTextureRedraw, PaintsTheArrowsGold) {
    Sheet parts(256U, 128U);
    parts.Fill(10, 10, 40, 40, 200, 255);
    parts.Fill(82, 50, 126, 62, 40, 255);
    for (uint32_t y = 50; y < 62; ++y)
        for (uint32_t x = 82; x < 126; ++x) parts.Pixels[(static_cast<size_t>(y) * 256U + x) * 4U + 1U] = 200U;
    ASSERT_TRUE(LooksRedrawable(parts.Pixels, 256U, 128U));
    const auto redrawn = RedrawPicture(parts.Pixels, 256U, 128U);
    ASSERT_EQ(redrawn.size(), parts.Pixels.size() * kMapRedrawScale * kMapRedrawScale);
    const auto at = [&](uint32_t x, uint32_t y) { return &redrawn[(static_cast<size_t>(y) * 256U * kMapRedrawScale + x) * 4U]; };
    const auto* arrow = at(88U * kMapRedrawScale, 56U * kMapRedrawScale);
    EXPECT_GT(arrow[0], arrow[1]);
    EXPECT_EQ(arrow[3], 255U);
    EXPECT_EQ(at(81U * kMapRedrawScale, 63U * kMapRedrawScale)[3], 0U); // beside its tip
    EXPECT_EQ(at(25U * kMapRedrawScale, 25U * kMapRedrawScale)[0], 200U); // the rest stays
    parts.Fill(98, 50, 110, 62, 200, 255);
    EXPECT_FALSE(LooksRedrawable(parts.Pixels, 256U, 128U));
}

TEST(MapTextureRedraw, RedrawsPlaceNames) {
    const auto sheet = Lettering();
    ASSERT_TRUE(LooksLikeLettering(sheet.Pixels, 256U, 32U));
    const auto redrawn = RedrawPicture(sheet.Pixels, 256U, 32U);
    ASSERT_EQ(redrawn.size(), sheet.Pixels.size() * kMapRedrawScale * kMapRedrawScale);
    const auto stroke = GreyAt(redrawn, 256U, 44U * kMapRedrawScale + 4U, 16U * kMapRedrawScale);
    EXPECT_NEAR(stroke[0], 220, 4);
    EXPECT_GE(stroke[1], 250U);
    const auto outline = GreyAt(redrawn, 256U, 41U * kMapRedrawScale, 16U * kMapRedrawScale);
    EXPECT_LT(outline[0], 30U);
    EXPECT_GE(outline[1], 200U);
    EXPECT_EQ(GreyAt(redrawn, 256U, 10U * kMapRedrawScale, 16U * kMapRedrawScale)[1], 0U);
}

TEST(MapTextureRedraw, EnlargesSheetsWithCleanEdges) {
    constexpr uint32_t kSide = 32U, kScale = 8U;
    Sheet sheet(kSide, kSide);
    // The lower left half of the picture, cut along the diagonal.
    for (uint32_t y = 0; y < kSide; ++y) sheet.Fill(0, y, y, y + 1U, 200, 255);
    const auto large = EnlargeSharp(sheet.Pixels, kSide, kSide, kScale);
    ASSERT_EQ(large.size(), sheet.Pixels.size() * kScale * kScale);
    const auto wide = kSide * kScale;
    // Flat parts keep their colour, clear ones stay clear, no pixel is brighter.
    EXPECT_EQ(GreyAt(large, kSide, 4U * kScale, 28U * kScale)[0], 200U);
    EXPECT_EQ(GreyAt(large, kSide, 4U * kScale, 28U * kScale)[1], 255U);
    EXPECT_EQ(GreyAt(large, kSide, 28U * kScale, 4U * kScale)[1], 0U);
    // The edge is a straight line, not a stair, and only a few pixels soft.
    int least = 1000, most = -1000;
    for (uint32_t y = 8U * kScale; y < 24U * kScale; ++y) {
        uint32_t x = 0U, soft = 0U;
        for (uint32_t at = 0; at < wide; ++at) {
            const auto alpha = GreyAt(large, kSide, at, y)[1];
            if (alpha >= 128U) x = at;
            soft += alpha > 12U && alpha < 243U ? 1U : 0U;
        }
        least = std::min(least, static_cast<int>(x) - static_cast<int>(y));
        most = std::max(most, static_cast<int>(x) - static_cast<int>(y));
        EXPECT_LE(soft, 10U);
    }
    EXPECT_LE(most - least, 4);
    EXPECT_TRUE(EnlargeSharp(sheet.Pixels, kSide, kSide + 1U, kScale).empty());
}

TEST(MapTextureRedraw, TakesKnownSheetsFromTheProgram) {
    const std::vector<uint8_t> native(16U, 7U);
    std::vector<uint8_t> made;
    SetSheetLibrary({[&](std::span<const uint8_t> bytes, uint32_t width, uint32_t) { return width == 8U && bytes[0] == 7U ? 3U : 0U; },
                     [](uint32_t sheet, std::span<const uint8_t>, std::vector<uint8_t>& large, uint32_t) { large[0] = static_cast<uint8_t>(sheet); },
                     [&](uint32_t) { return std::move(made); }});
    EXPECT_EQ(FindSheet(native, 8U, 8U), 3U);
    EXPECT_EQ(FindSheet(native, 16U, 8U), 0U);
    Sheet sheet(8U, 8U);
    sheet.Fill(0, 0, 8, 8, 90, 255);
    EXPECT_EQ(RedrawKnownSheet(3U, sheet.Pixels, 8U, 8U)[0], 3U);
    made.assign(sheet.Pixels.size() * 64U, 55U);
    EXPECT_EQ(RedrawKnownSheet(3U, sheet.Pixels, 8U, 8U)[1], 55U);
    SetSheetLibrary({});
    EXPECT_EQ(FindSheet(native, 8U, 8U), 0U);
    EXPECT_EQ(SheetScale(512U, 256U), 8U);
    EXPECT_EQ(SheetScale(512U, 512U), 4U);
}

TEST(MapTextureRedraw, LeavesOtherSheetsAlone) {
    Sheet full(256U, 256U);
    full.Fill(0, 0, 256, 256, 90, 255); // opaque, no clear lines
    EXPECT_FALSE(LooksRedrawable(full.Pixels, 256U, 256U));
    EXPECT_TRUE(RedrawPicture(full.Pixels, 256U, 256U).empty());
    auto coloured = Lettering();
    coloured.Pixels[(16U * 256U + 44U) * 4U + 2U] = 90U; // one coloured pixel
    EXPECT_FALSE(LooksRedrawable(coloured.Pixels, 256U, 32U));
    Sheet bare(256U, 32U);
    bare.Fill(40, 8, 200, 24, 220, 255); // light, no outline
    EXPECT_FALSE(LooksRedrawable(bare.Pixels, 256U, 32U));
}

TEST(MapTextureRedraw, LeavesPackPicturesWithoutDarkFrames) {
    Sheet picture(256U, 256U);
    picture.Fill(40, 40, 200, 200, 180, 255);
    const auto before = picture.Pixels;
    EXPECT_FALSE(SmoothDarkFrames(picture.Pixels, 256U, 256U, 4U));
    EXPECT_EQ(picture.Pixels, before);
}

} // namespace
