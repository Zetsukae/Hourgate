#include "mm3d_play_icons.h"

#include "mm3d_archive.h"
#include "oot3d/renderer/pica_texture_decode.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <iostream>
#include <span>

namespace Oot3dNativeGame::Mm3dPlay {
namespace {

constexpr float kAside = -0.45F; // a quarter view from the left

struct Recipe {
  std::uint8_t Item;
  std::string_view Archive;
  std::string_view Model;
  float Turn = kAside, Tilt = 0.22F, Roll = 0.0F;
};

constexpr auto kRecipes = std::to_array<Recipe>({
    {0x00, "zelda2_gi_ocarina", "drop_gi_ocarina"},
    {0x01, "zelda2_gi_bow", "zelda_gi_bow_menu"},
    {0x02, "zelda2_gi_fire_arrow", "zelda2_gi_fire_arrow"},
    {0x03, "zelda2_gi_ice_arrow", "zelda2_gi_ice_arrow"},
    {0x04, "zelda2_gi_light_arrow", "zelda2_gi_light_arrow"},
    {0x06, "zelda_gi_bomb_1", "zelda_gi_bomb_1"},
    {0x07, "zelda_gi_bomb_2", "zelda_gi_bomb_2"},
    {0x08, "zelda_gi_stick", "zelda_gi_stick"},
    {0x09, "zelda_gi_nuts", "zelda_gi_nuts"},
    {0x0A, "zelda_gi_bean", "zelda_gi_bean"},
    {0x0C, "zelda2_gi_bigbomb", "zelda_gi_bigbomb"},
    {0x0D, "zelda2_gi_camera", "zelda_gi_camera"},
    {0x0E, "zelda_gi_glasses", "zelda_gi_glasses"},
    {0x0F, "zelda2_gi_hookshot", "zelda_gi_hookshot"},
    {0x10, "zelda2_gi_sword_4", "zelda_gi_sword_4"},
    {0x12, "zelda_gi_bottle", "zelda_gi_bottle"},
    {0x13, "zelda2_gi_bottle_red", "zelda_gi_bottle_red"},
    {0x14, "zelda2_gi_bottle_red", "zelda_gi_bottle_green"},
    {0x15, "zelda2_gi_bottle_red", "zelda_gi_bottle_blue"},
    {0x16, "zelda2_gi_bottle_04", "zelda_gi_fairybottle"},
    {0x17, "zelda2_gi_dekuqueen", "zelda2_gi_dekuqueen"},
    {0x18, "zelda_gi_milk", "zelda_gi_milk"},
    {0x19, "zelda_gi_milk", "zelda_gi_milk_2"},
    {0x1A, "zelda_gi_fish", "zelda_gi_fish_menu"},
    {0x1B, "zelda_gi_insect", "zelda_gi_insect_menu"},
    {0x1F, "zelda2_gi_water", "zelda2_gi_water"},
    {0x20, "zelda2_gi_onsen", "zelda2_gi_onsen"},
    {0x21, "zelda2_gi_bottle_15", "zelda_gi_zoraegg_bottle"},
    {0x22, "zelda2_gi_bottle_16", "zelda_gi_goldbottle"},
    {0x23, "zelda2_gi_magicmushroom", "zelda2_gi_magicmushroom"},
    {0x24, "zelda2_gi_seahorse", "zelda2_gi_seahorse"},
    {0x25, "zelda2_gi_bottle_21", "zelda_gi_supermilk"},
    {0x28, "zelda2_gi_reserve00", "zelda_gi_moontears"},
    {0x29, "zelda2_gi_reserve01", "zelda_gi_certificate_0"},
    {0x2A, "zelda2_gi_reserve01", "zelda_gi_certificate_1"},
    {0x2B, "zelda2_gi_reserve01", "zelda_gi_certificate_2"},
    {0x2C, "zelda2_gi_reserve01", "zelda_gi_certificate_3"},
    {0x2D, "zelda2_gi_reserve_b_00", "zelda_gi_hotelkey"},
    {0x2E, "zelda2_gi_reserve_b_01", "zelda_gi_express"},
    {0x2F, "zelda2_gi_reserve_c_00", "zelda_gi_letter"},
    {0x30, "zelda2_gi_reserve_c_01", "zelda_gi_pendant_menu"},
    {0x32, "zelda2_gi_nutsmask", "mask_gi_deknuts"},
    {0x33, "zelda2_gi_goronmask", "mask_gi_goron"},
    {0x34, "zelda2_gi_zoramask", "mask_gi_zora"},
    {0x35, "zelda2_gi_mask03", "mask_gi_demon"},
    {0x36, "zelda_gi_truth_mask", "mask_gi_truth"},
    {0x37, "zelda2_gi_mask05", "mask_gi_kafei"},
    {0x38, "zelda2_gi_mask06", "mask_gi_nightwalk"},
    {0x39, "zelda_gi_rabit_mask", "mask_gi_rabbit"},
    {0x3A, "zelda_gi_ki_tan_mask", "mask_gi_keaton"},
    {0x3B, "zelda2_gi_mask09", "mask_gi_garo"},
    {0x3C, "zelda2_gi_mask10", "mask_gi_romani"},
    {0x3D, "zelda2_gi_mask11", "mask_gi_chairman"},
    {0x3E, "zelda2_gi_mask12", "mask_gi_posthat"},
    {0x3F, "zelda2_gi_mask13", "mask_gi_couple"},
    {0x40, "zelda2_gi_mask14", "mask_gi_fairy"},
    {0x41, "zelda2_gi_mask15", "mask_gi_gibudo"},
    {0x42, "zelda2_gi_mask16", "mask_gi_frog"},
    {0x43, "zelda2_gi_mask17", "mask_gi_camaro"},
    {0x44, "zelda2_gi_mask18", "mask_gi_captain"},
    {0x45, "zelda2_gi_stonemask", "mask_gi_stone"},
    {0x46, "zelda2_gi_mask20", "mask_gi_bremen"},
    {0x47, "zelda2_gi_mask21", "mask_gi_bomb"},
    {0x48, "zelda2_gi_mask22", "mask_gi_pig"},
    {0x49, "zelda2_gi_mask23", "mask_gi_giant"},
    {0x4D, "zelda2_gi_sword_1", "zelda_gi_sword_1"},
    {0x4E, "zelda2_gi_sword_2", "zelda_gi_sword_2"},
    {0x4F, "zelda2_gi_sword_3", "zelda_gi_sword_3"},
    {0x50, "zelda2_gi_fishing_ticket", "zelda2_gi_fishing_ticket"},
    {0x51, "zelda2_gi_shield_01", "zelda_gi_shield_01"},
    {0x52, "zelda2_gi_shield_02", "zelda_gi_shield_02"},
    {0x53, "zelda_gi_arrowcase", "zelda_gi_arrowcase_0"},
    {0x54, "zelda_gi_arrowcase", "zelda_gi_arrowcase_1"},
    {0x55, "zelda_gi_arrowcase", "zelda_gi_arrowcase_2"},
    {0x56, "zelda_gi_bombpouch", "zelda_gi_bombpouch_0"},
    {0x57, "zelda_gi_bombpouch", "zelda_gi_bombpouch_1"},
    {0x58, "zelda_gi_bombpouch", "zelda_gi_bombpouch_2"},
    {0x5A, "zelda_gi_purse", "zelda_gi_purse_0"},
    {0x5B, "zelda_gi_purse", "zelda_gi_purse_1"},
    {0x6D, "zelda2_gi_schedule", "zelda_gi_schedule"},
    {0x6F, "zelda_gi_hearts", "zelda_gi_hearts_0"},
    {0x70, "zelda_gi_hearts", "zelda_gi_hearts_1"},
    {0x74, "zelda_gi_bosskey", "zelda_gi_bosskey"},
    {0x75, "zelda_gi_compass", "zelda_gi_compass"},
    {0x76, "zelda_gi_map", "zelda_gi_map"},
    {0x77, "zelda2_gi_strayfairy", "zelda2_gi_strayfairy"},
});

const Recipe *RecipeOf(std::uint8_t item) {
  if (item >= kTempleFairies && item < kIcons) item = 0x77U;
  const auto found = std::find_if(kRecipes.begin(), kRecipes.end(), [&](const Recipe &recipe) { return recipe.Item == item; });
  return found == kRecipes.end() ? nullptr : &*found;
}

// The whole model in shades of one colour.
void Paint(Play::ItemModel &model, const std::array<float, 3> &color) {
  const auto grey = [](float *rgb) { rgb[0] = rgb[1] = rgb[2] = std::max({rgb[0], rgb[1], rgb[2]}); };
  for (auto &texture : model.Textures)
    for (std::size_t at = 0; at + 3U < texture.Texels.size(); at += 4U) grey(&texture.Texels[at]);
  for (auto &part : model.Parts)
    for (auto &vertex : part.Vertices) grey(vertex.Color.data());
  using Step = Play::ColorStep;
  for (auto &material : model.Materials) {
    for (auto &step : material.Steps) grey(step.Constant.data());
    Step last;
    last.Color = Step::Operation::Multiply, last.Alpha = Step::Operation::Replace;
    last.Colors[0].From = Step::Source::Before, last.Colors[1].From = Step::Source::Constant;
    last.Alphas[0].From = Step::Source::Before;
    last.Constant = {color[0], color[1], color[2], 1.0F};
    material.Steps.push_back(last);
  }
}

constexpr int kNativeSheet = 512, kNativeCell = 42;

// The game's sheet of small pictures as RGBA, or the texture pack's, `Times`
// as large; empty if it cannot be read.
struct SmallPictures {
  int Times = 1;
  std::shared_ptr<const std::vector<std::uint8_t>> Rgba8;
};
SmallPictures ReadNativeSheet(const GameFileReader &read) {
  const auto archive = Unpacked(read("layout", "Joker.Main.gar"));
  const auto file = FileOfArchive(archive, "icon_item_menu00.ctxb");
  if (file.size() < 0x24U || std::memcmp(file.data(), "ctxb", 4U) != 0) return {};
  const std::size_t record = std::size_t(Little32(file, 16U)) + 12U;
  const std::size_t pixels = std::size_t(Little32(file, 20U)) + Little32(file, record + 16U), size = Little32(file, record);
  if (Little32(file, record + 8U) != (std::uint32_t(kNativeSheet) << 16U | std::uint32_t(kNativeSheet))) return {};
  const auto kind = Little32(file, record + 12U);
  const std::uint8_t format = kind == 0x0000675BU ? 13U : kind == 0x80336752U ? 4U : 0U;
  if (pixels > file.size() || size > file.size() - pixels) return {};
  if (auto picture = Play::FindModelPicture({format, kNativeSheet, kNativeSheet, file.subspan(pixels, size)}, 4U); picture.Rgba8)
    return {static_cast<int>(picture.Width) / kNativeSheet, std::move(picture.Rgba8)};
  std::vector<std::uint8_t> rgba8;
  std::string error;
  if (!Oot3d::Renderer::DecodePicaTextureRgba8(format, kNativeSheet, kNativeSheet, file.subspan(pixels, size), rgba8, &error)) {
    std::cerr << "Majora's item pictures: " << error << "\n";
    return {};
  }
  return {1, std::make_shared<const std::vector<std::uint8_t>>(std::move(rgba8))};
}

// A small picture at the size of the others, along smooth curves.
void DrawNativeIcon(const SmallPictures &pictures, std::array<int, 2> at, std::span<std::uint8_t> out, std::uint32_t stride) {
  const auto cubic = [](float t) {
    t = std::fabs(t);
    return t < 1.0F ? (1.5F * t - 2.5F) * t * t + 1.0F : t < 2.0F ? ((-0.5F * t + 2.5F) * t - 4.0F) * t + 2.0F : 0.0F;
  };
  const auto &sheet = *pictures.Rgba8;
  const int cell = kNativeCell * pictures.Times, wide = kNativeSheet * pictures.Times;
  at = {at[0] * pictures.Times, at[1] * pictures.Times};
  const float step = static_cast<float>(cell) / static_cast<float>(kIconSize);
  for (std::uint32_t y = 0; y < kIconSize; ++y)
    for (std::uint32_t x = 0; x < kIconSize; ++x) {
      const float u = (static_cast<float>(x) + 0.5F) * step - 0.5F, v = (static_cast<float>(y) + 0.5F) * step - 0.5F;
      const int left = static_cast<int>(std::floor(u)) - 1, top = static_cast<int>(std::floor(v)) - 1;
      std::array<float, 4> sum{};
      for (int row = 0; row < 4; ++row)
        for (int column = 0; column < 4; ++column) {
          const int sx = left + column, sy = top + row;
          if (sx < 0 || sy < 0 || sx >= cell || sy >= cell || at[0] + sx >= wide || at[1] + sy >= wide) continue;
          const auto *texel = &sheet[static_cast<std::size_t>((at[1] + sy) * wide + at[0] + sx) * 4U];
          const float weight = cubic(u - static_cast<float>(sx)) * cubic(v - static_cast<float>(sy)), alpha = static_cast<float>(texel[3]) * weight;
          for (std::size_t channel = 0; channel < 3U; ++channel) sum[channel] += static_cast<float>(texel[channel]) * alpha;
          sum[3] += alpha;
        }
      if (sum[3] <= 0.5F) continue;
      auto *to = &out[static_cast<std::size_t>(y) * stride + x * 4U];
      for (std::size_t channel = 0; channel < 3U; ++channel) to[channel] = static_cast<std::uint8_t>(std::clamp(sum[channel] / sum[3], 0.0F, 255.0F));
      to[3] = static_cast<std::uint8_t>(std::clamp(sum[3], 0.0F, 255.0F));
    }
}

} // namespace

std::optional<std::array<float, 4>> IconPlace(std::uint8_t item) noexcept {
  if (item >= kIcons) return std::nullopt;
  const auto column = static_cast<float>(item % kIconColumns), row = static_cast<float>(item / kIconColumns);
  return std::array<float, 4>{column / static_cast<float>(kIconColumns), row / static_cast<float>(kIconRows),
                              1.0F / static_cast<float>(kIconColumns), 1.0F / static_cast<float>(kIconRows)};
}

std::optional<std::array<int, 2>> NativeIconPlace(std::uint8_t item) noexcept {
  // The sheet leaves out what the game never shows.
  int at = -1;
  if (item <= 0x04U) at = item;
  else if (item >= 0x06U && item <= 0x0AU) at = item - 1;
  else if (item >= 0x0CU && item <= 0x10U) at = item - 2;
  else if (item >= 0x12U && item <= 0x25U) at = item - 3;
  else if (item >= 0x28U && item <= 0x30U) at = item - 5;
  else if (item >= 0x32U && item <= 0x49U) at = item - 2;
  else if (item >= 0x4AU && item <= 0x58U) at = item - 2;
  else if (item == 0x5AU || item == 0x5BU) at = item - 3;
  else if (item >= 0x5DU && item <= 0x60U) at = item - 4;
  else if (item >= 0x6DU && item <= 0x70U) at = item - 0x6D + 93;
  else if (item >= 0x74U && item <= 0x78U) at = item - 0x74 + 97;
  if (at < 0) return std::nullopt;
  return std::array<int, 2>{(at % 12) * kNativeCell, (at / 12) * kNativeCell};
}

ItemModels ReadItemModels(std::uint8_t item, const GameFileReader &read) {
  ItemModels made;
  const auto *recipe = RecipeOf(item);
  if (recipe == nullptr) return made;
  const auto archive = Unpacked(read("actors", std::string(recipe->Archive) + ".gar.lzs"));
  for (const auto &model : Play::ModelsOfArchive(archive))
    if (model.Name == recipe->Model) made.Models.push_back(Play::ReadItemModel(model.Bytes));
  made.Turn = recipe->Turn;
  // Woodfall, Snowhead, Great Bay, Stone Tower.
  constexpr std::array<std::array<float, 3>, 4> kTemples{{{1.0F, 0.46F, 0.72F}, {0.45F, 0.95F, 0.42F}, {0.42F, 0.68F, 1.0F}, {1.0F, 0.88F, 0.32F}}};
  if (item >= kTempleFairies)
    for (auto &model : made.Models) Paint(model, kTemples[item - kTempleFairies]);
  return made;
}

IconSheet DrawIconSheet(const GameFileReader &read) {
  IconSheet sheet{kIconSize * kIconColumns, kIconSize * kIconRows, {}};
  const auto stride = sheet.Width * 4U;
  sheet.Rgba8.assign(static_cast<std::size_t>(stride) * sheet.Height, 0U);
  SmallPictures native;
  try {
    native = ReadNativeSheet(read);
  } catch (const std::exception &error) {
    std::cerr << "Majora's item pictures: " << error.what() << "\n";
  }
  for (std::size_t item = 0; item < kIcons; ++item) {
    const auto number = static_cast<std::uint8_t>(item);
    const std::size_t first = (item / kIconColumns) * kIconSize * std::size_t(stride) + (item % kIconColumns) * kIconSize * 4U;
    try {
      if (const auto *recipe = RecipeOf(number)) {
        const auto models = ReadItemModels(number, read);
        if (!models.Models.empty()) {
          const auto picture = Play::DrawItemModels(models.Models, kIconSize, {recipe->Turn, recipe->Tilt, 0.0F});
          for (std::uint32_t y = 0; y < kIconSize; ++y)
            std::copy_n(&picture.Rgba8[std::size_t(y) * kIconSize * 4U], kIconSize * 4U, &sheet.Rgba8[first + std::size_t(y) * stride]);
          continue;
        }
      }
    } catch (const std::exception &error) {
      std::cerr << "Majora's item " << item << ": " << error.what() << "\n";
    }
    if (const auto place = NativeIconPlace(number); place && native.Rgba8)
      DrawNativeIcon(native, *place, std::span(sheet.Rgba8).subspan(first), stride);
  }
  return sheet;
}

} // namespace Oot3dNativeGame::Mm3dPlay
