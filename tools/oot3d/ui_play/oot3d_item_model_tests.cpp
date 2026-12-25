// The item models of the pause menu, with a model made here: a red square
// that looks at the eye and has no back.
#include "oot3d_item_model_view.h"
#include "oot3d_play_ui.h"

#include <chrono>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <thread>

namespace {

using namespace Oot3dNativeGame::Play;
using Bytes = std::vector<std::uint8_t>;

void Expect(bool condition, const char *what) {
  if (!condition) throw std::runtime_error(what);
}

template <typename T> void Put(Bytes &file, std::size_t at, T value) {
  if (file.size() < at + sizeof(T)) file.resize(at + sizeof(T));
  std::memcpy(file.data() + at, &value, sizeof(T));
}
void Name(Bytes &file, std::size_t at, std::string_view name) {
  for (std::size_t index = 0; index < name.size(); ++index) Put(file, at + index, static_cast<std::uint8_t>(name[index]));
}
void U16(Bytes &file, std::size_t at, unsigned value) { Put(file, at, static_cast<std::uint16_t>(value)); }
void U32(Bytes &file, std::size_t at, std::size_t value) { Put(file, at, static_cast<std::uint32_t>(value)); }

Bytes Square() {
  constexpr std::size_t kBones = 0x44, kMaterials = 0x80, kTextures = 0x240, kShapes = 0x280, kVertices = 0x500, kIndices = 0x600, kPixels = 0x620;
  Bytes file;
  Name(file, 0, "cmb ");
  U32(file, 0x24, kBones), U32(file, 0x28, kMaterials), U32(file, 0x2C, kTextures), U32(file, 0x30, kShapes);
  U32(file, 0x38, kVertices), U32(file, 0x3C, kIndices), U32(file, 0x40, kPixels);
  Name(file, kBones, "skl "), U32(file, kBones + 8, 1), U16(file, kBones + 0x12, 0xFFFF);
  for (std::size_t axis = 0; axis < 3; ++axis) Put(file, kBones + 0x14 + axis * 4, 1.0F);
  // One material: twice the vertex colour times the texture.
  Name(file, kMaterials, "mats"), U32(file, kMaterials + 8, 1);
  const auto material = kMaterials + 12;
  Put(file, material + 4, std::uint8_t{1});
  U32(file, material + 8, 1), U16(file, material + 0x18, 0x2901), U16(file, material + 0x1A, 0x2901);
  Put(file, material + 0x5A, std::uint8_t{1}), Put(file, material + 0x5C, 1.0F), Put(file, material + 0x60, 1.0F);
  U32(file, material + 0xA8, 0xFF808080U);
  U32(file, material + 0x120, 1), U16(file, material + 0x124, 0);
  Put(file, material + 0x135, std::uint8_t{1});
  const auto step = material + 0x15C;
  U16(file, step, 0x2100), U16(file, step + 2, 0x1E01), U16(file, step + 4, 2), U16(file, step + 6, 1);
  U16(file, step + 0xC, 0x8577), U16(file, step + 0xE, 0x84C0), U16(file, step + 0x12, 0x300), U16(file, step + 0x14, 0x300);
  U16(file, step + 0x18, 0x8577), U16(file, step + 0x1E, 0x302);
  // An 8 x 8 texture, all red.
  Name(file, kTextures, "tex "), U32(file, kTextures + 8, 1);
  const auto texture = kTextures + 12;
  U32(file, texture, 128), U16(file, texture + 8, 8), U16(file, texture + 0xA, 8), U16(file, texture + 0xC, 0x6754), U16(file, texture + 0xE, 0x8363);
  Name(file, kShapes, "sklm"), U32(file, kShapes + 8, 0x10), U32(file, kShapes + 0xC, 0x30);
  Name(file, kShapes + 0x10, "mshs"), U32(file, kShapes + 0x18, 1), U32(file, kShapes + 0x20, 0);
  const auto list = kShapes + 0x30, shape = list + 0x20, group = shape + 0x110, triangles = group + 0x20;
  Name(file, list, "shp "), U32(file, list + 8, 1), U16(file, list + 0x10, 0x20);
  Name(file, shape, "sepd"), U16(file, shape + 8, 1), U16(file, shape + 0xA, 1), U16(file, shape + 0x108, 0x110);
  Put(file, shape + 0x28, 1.0F), U16(file, shape + 0x2C, 0x1406);
  Name(file, group, "prms"), U16(file, group + 0xE, 1), U32(file, group + 0x10, 0x18), U32(file, group + 0x14, 0x20);
  Name(file, triangles, "prm "), U32(file, triangles + 8, 1), U16(file, triangles + 0x10, 0x1401), U16(file, triangles + 0x14, 6);
  Name(file, kVertices, "vatr"), U32(file, kVertices + 0xC, 48), U32(file, kVertices + 0x10, 0x40);
  constexpr float corners[4][2]{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (std::size_t corner = 0; corner < 4; ++corner)
    for (std::size_t axis = 0; axis < 3; ++axis) Put(file, kVertices + 0x40 + corner * 12 + axis * 4, axis < 2 ? corners[corner][axis] : 0.0F);
  constexpr std::uint8_t order[6]{0, 1, 2, 0, 2, 3};
  for (std::size_t index = 0; index < 6; ++index) Put(file, kIndices + index, order[index]);
  for (std::size_t texel = 0; texel < 64; ++texel) U16(file, kPixels + texel * 2, 0xF800);
  return file;
}

Bytes Archive(std::string_view name) {
  const auto model = Square();
  Bytes file;
  Name(file, 0, std::string_view("ZAR\x01", 4));
  U16(file, 0xA, 1), U32(file, 0x10, 0x20), U32(file, 0x14, 0x28);
  U32(file, 0x20, model.size()), U32(file, 0x24, 0x30), U32(file, 0x28, 0x80);
  Name(file, 0x30, "Model/" + std::string(name) + ".cmb");
  file.resize(0x80);
  file.insert(file.end(), model.begin(), model.end());
  return file;
}

std::array<int, 4> PixelAt(const ModelPicture &picture, std::uint32_t x, std::uint32_t y) {
  const auto *pixel = &picture.Rgba8[(static_cast<std::size_t>(y) * picture.Size + x) * 4U];
  return {pixel[0], pixel[1], pixel[2], pixel[3]};
}

void TestReading() {
  const auto file = Square();
  const auto model = ReadItemModel(file);
  Expect(model.Parts.size() == 1U && model.Parts[0].Vertices.size() == 4U && model.Parts[0].Triangles.size() == 6U, "the item model lost its square");
  Expect(model.Textures.size() == 1U && model.Textures[0].Width == 32U, "the item model lost its texture");
  // Whatever is missing at the end is told, and nothing is read beyond it.
  for (std::size_t size = 0; size + 1U < file.size(); size += 7U) {
    bool told = false;
    const Bytes cut(file.begin(), file.begin() + static_cast<std::ptrdiff_t>(size));
    try {
      (void)ReadItemModel(cut);
    } catch (const std::runtime_error &) {
      told = true;
    }
    Expect(told, "half an item model was taken for a whole one");
  }
  const auto archive = Archive("zelda_gi_stick");
  const auto models = ModelsOfArchive(archive);
  Expect(models.size() == 1U && models[0].Name == "zelda_gi_stick" && models[0].Bytes.size() == file.size(), "the archive's model was not found");
}

void TestDrawingModels() {
  const auto model = ReadItemModel(Square());
  const auto front = DrawItemModels({&model, 1U}, 64U, {0.0F, 0.0F, 0.0F});
  const auto middle = PixelAt(front, 32U, 32U);
  Expect(middle[0] > 240 && middle[1] < 8 && middle[2] < 8 && middle[3] == 255, "the item model has the wrong colour");
  Expect(PixelAt(front, 0U, 0U)[3] == 0, "the item model fills its whole picture");
  std::size_t covered = 0U;
  for (std::size_t pixel = 3; pixel < front.Rgba8.size(); pixel += 4U) covered += front.Rgba8[pixel] != 0U;
  Expect(covered > 2800U && covered < 3200U, "the item model has the wrong size");
  const auto back = DrawItemModels({&model, 1U}, 64U, {3.14159F, 0.0F, 0.0F});
  Expect(PixelAt(back, 32U, 32U)[3] == 0, "a face that looks away was drawn");
  auto upright = model;
  upright.Upright = true;
  Expect(PixelAt(DrawItemModels({&upright, 1U}, 64U, {3.14159F, 0.0F, 0.0F}), 32U, 32U)[3] == 255, "a flame turned away");
}

void TestRecipes() {
  const auto recipes = ItemModelRecipes();
  for (std::size_t index = 0; index < recipes.size(); ++index) {
    Expect(index == 0U || recipes[index - 1U].Item < recipes[index].Item, "the item models are not in order");
    Expect(RecipeOfItem(recipes[index].Item) == &recipes[index], "an item model is not found by its item");
    Expect(std::fabs(TurnAfter(recipes[index], 0.0F) - recipes[index].Turn) < 1.0e-5F, "an item model jumps as it starts");
  }
  Expect(RecipeOfItem(0x6F) == nullptr && RecipeOfItem(kNoItem) == nullptr, "an item without a model has one");
}

void TestView() {
  using State = ItemModelView::State;
  const auto wait = [](ItemModelView &view, std::uint8_t item) {
    auto state = view.Show(item, 64U, 0.01F);
    for (int tries = 0; state == State::Loading && tries < 500; ++tries) {
      std::this_thread::sleep_for(std::chrono::milliseconds(2));
      state = view.Show(item, 64U, 0.01F);
    }
    return state;
  };
  ItemModelView view;
  Expect(view.Show(0x00, 64U, 0.0F) == State::None, "an item turns without the game's files");
  view.SetSource([](const std::string &name) { return name == "zelda_gi_stick.zar" ? Archive("zelda_gi_stick") : Bytes{}; });
  Expect(view.Show(0x00, 64U, 0.0F) == State::Loading, "a model was there before it was read");
  Expect(wait(view, 0x00) == State::Ready, "the model never came");
  oot3d::ui::UiTexturePixels pixels;
  Expect(view.Resolve(pixels) && pixels.width == 64U && pixels.live_version != 0U, "the model has no picture");
  // Another item never shows the one before, and one without a file is flat.
  Expect(view.Show(0x01, 64U, 0.01F) == State::Loading, "the model before was shown for the next item");
  Expect(wait(view, 0x01) == State::None, "an item without its file has a model");
  Expect(view.Show(std::nullopt, 64U, 0.01F) == State::None, "nothing chosen shows a model");
  Expect(wait(view, 0x00) == State::Ready, "the first model did not come back");
}

} // namespace

void TestItemModels() {
  TestReading();
  TestDrawingModels();
  TestRecipes();
  TestView();
}
