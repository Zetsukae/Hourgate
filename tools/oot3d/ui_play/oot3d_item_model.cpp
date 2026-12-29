#include "oot3d_item_model.h"

#include "oot3d/renderer/pica_texture_decode.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <optional>
#include <stdexcept>

namespace Oot3dNativeGame::Play {
namespace {

class Reader {
public:
  explicit Reader(std::span<const std::uint8_t> bytes) : mBytes(bytes) {}
  template <typename T> [[nodiscard]] T At(std::size_t offset) const {
    if (offset > mBytes.size() || mBytes.size() - offset < sizeof(T)) throw std::runtime_error("the item model is cut short");
    T value;
    std::memcpy(&value, mBytes.data() + offset, sizeof(T));
    return value;
  }
  [[nodiscard]] std::uint8_t U8(std::size_t offset) const { return At<std::uint8_t>(offset); }
  [[nodiscard]] std::uint16_t U16(std::size_t offset) const { return At<std::uint16_t>(offset); }
  [[nodiscard]] std::uint32_t U32(std::size_t offset) const { return At<std::uint32_t>(offset); }
  [[nodiscard]] float F32(std::size_t offset) const { return At<float>(offset); }
  [[nodiscard]] std::span<const std::uint8_t> Part(std::size_t offset, std::size_t size) const {
    if (offset > mBytes.size() || mBytes.size() - offset < size) throw std::runtime_error("the item model is cut short");
    return mBytes.subspan(offset, size);
  }
  void Expect(std::size_t offset, std::string_view name) const {
    const auto part = Part(offset, name.size());
    if (!std::equal(name.begin(), name.end(), part.begin(), [](char a, std::uint8_t b) { return static_cast<std::uint8_t>(a) == b; }))
      throw std::runtime_error("the item model has no " + std::string(name) + " where it should");
  }
  [[nodiscard]] std::string Text(std::size_t offset) const {
    std::string text;
    while (const auto letter = U8(offset++)) text.push_back(static_cast<char>(letter));
    return text;
  }

private:
  std::span<const std::uint8_t> mBytes;
};

// More than any item has; a damaged file must not ask for all the memory.
constexpr std::uint32_t kMost = 4096U;
std::uint32_t Counted(std::uint32_t count) {
  if (count > kMost) throw std::runtime_error("the item model counts too many parts");
  return count;
}

constexpr std::uint32_t kUnsignedByte = 0x1401U, kUnsignedShort = 0x1403U;

float Scalar(const Reader &file, std::size_t offset, std::uint32_t type, std::size_t index) {
  switch (type) {
  case 0x1400U: return static_cast<float>(file.At<std::int8_t>(offset + index));
  case kUnsignedByte: return static_cast<float>(file.U8(offset + index));
  case 0x1402U: return static_cast<float>(file.At<std::int16_t>(offset + index * 2U));
  case kUnsignedShort: return static_cast<float>(file.U16(offset + index * 2U));
  case 0x1406U: return file.F32(offset + index * 4U);
  default: throw std::runtime_error("the item model has numbers of an unknown kind");
  }
}

std::uint8_t NativeFormat(std::uint32_t format, std::uint32_t type) {
  constexpr std::uint32_t kRgba = 0x6752U, kRgb = 0x6754U, kAlpha = 0x6756U, kLight = 0x6757U, kLightAlpha = 0x6758U;
  if (format == 0x675AU) return 12U;
  if (format == 0x675BU) return 13U;
  if (format == kRgba) return type == 0x8034U ? 2U : type == 0x8033U ? 4U : 0U;
  if (format == kRgb) return type == 0x8363U ? 3U : 1U;
  if (format == kLightAlpha) return type == kUnsignedByte ? 5U : 9U;
  if (format == kLight) return type == kUnsignedByte ? 7U : 10U;
  if (format == kAlpha) return type == kUnsignedByte ? 8U : 11U;
  throw std::runtime_error("the item model has a texture of an unknown kind");
}

std::size_t NativeBytes(std::uint8_t format, std::uint32_t width, std::uint32_t height) {
  constexpr std::array<std::uint8_t, 14> kBits{32, 24, 16, 16, 16, 16, 16, 8, 8, 8, 4, 4, 4, 8};
  return std::size_t(width) * height * kBits[format] / 8U;
}

int Wrapped(int at, int size, std::uint32_t mode) {
  if (mode == 0x812FU || mode == 0x812DU) return std::clamp(at, 0, size - 1);
  if (mode == 0x8370U) {
    const int twice = ((at % (2 * size)) + 2 * size) % (2 * size);
    return twice < size ? twice : 2 * size - 1 - twice;
  }
  return ((at % size) + size) % size;
}

// The game's textures are small and stand large here: four times their size
// along smooth curves, so that no texel shows as a square or a diamond.
constexpr int kFiner = 4;
ModelTexture Finer(const std::vector<std::uint8_t> &rgba8, int width, int height, std::uint32_t wrapS, std::uint32_t wrapT) {
  const auto weights = [](float t) {
    return std::array<float, 4>{((-0.5F * t + 1.0F) * t - 0.5F) * t, (1.5F * t - 2.5F) * t * t + 1.0F, ((-1.5F * t + 2.0F) * t + 0.5F) * t,
                                (0.5F * t - 0.5F) * t * t};
  };
  std::array<std::array<float, 4>, kFiner> steps{};
  std::array<int, kFiner> firsts{};
  for (int step = 0; step < kFiner; ++step) {
    const float at = (static_cast<float>(step) + 0.5F) / static_cast<float>(kFiner) - 0.5F;
    firsts[static_cast<std::size_t>(step)] = static_cast<int>(std::floor(at)) - 1;
    steps[static_cast<std::size_t>(step)] = weights(at - std::floor(at));
  }
  const auto wide = static_cast<std::size_t>(width * kFiner), high = static_cast<std::size_t>(height * kFiner);
  std::vector<float> rows(wide * static_cast<std::size_t>(height) * 4U);
  for (int y = 0; y < height; ++y)
    for (std::size_t x = 0; x < wide; ++x) {
      const auto step = x % kFiner;
      auto *out = &rows[(static_cast<std::size_t>(y) * wide + x) * 4U];
      for (int tap = 0; tap < 4; ++tap) {
        const int from = Wrapped(static_cast<int>(x / kFiner) + firsts[step] + tap, width, wrapS);
        const auto *texel = &rgba8[static_cast<std::size_t>(y * width + from) * 4U];
        for (int channel = 0; channel < 4; ++channel) out[channel] += static_cast<float>(texel[channel]) / 255.0F * steps[step][static_cast<std::size_t>(tap)];
      }
    }
  ModelTexture texture{static_cast<std::uint32_t>(wide), static_cast<std::uint32_t>(high), std::vector<float>(wide * high * 4U)};
  for (std::size_t y = 0; y < high; ++y) {
    const auto step = y % kFiner;
    for (int tap = 0; tap < 4; ++tap) {
      const auto from = static_cast<std::size_t>(Wrapped(static_cast<int>(y / kFiner) + firsts[step] + tap, height, wrapT));
      const float weight = steps[step][static_cast<std::size_t>(tap)];
      for (std::size_t at = 0; at < wide * 4U; ++at) texture.Texels[y * wide * 4U + at] += rows[from * wide * 4U + at] * weight;
    }
  }
  for (auto &value : texture.Texels) value = std::clamp(value, 0.0F, 1.0F);
  return texture;
}

struct Transform {
  std::array<float, 9> Turn{1, 0, 0, 0, 1, 0, 0, 0, 1}; // rows
  std::array<float, 3> Shift{};
  [[nodiscard]] std::array<float, 3> Direction(const std::array<float, 3> &v) const {
    return {Turn[0] * v[0] + Turn[1] * v[1] + Turn[2] * v[2], Turn[3] * v[0] + Turn[4] * v[1] + Turn[5] * v[2],
            Turn[6] * v[0] + Turn[7] * v[1] + Turn[8] * v[2]};
  }
  [[nodiscard]] std::array<float, 3> Point(const std::array<float, 3> &v) const {
    const auto turned = Direction(v);
    return {turned[0] + Shift[0], turned[1] + Shift[1], turned[2] + Shift[2]};
  }
};

// Majora's Mask 3D stores the same models with a little more in each part.
constexpr std::uint32_t kMajora = 10U;

std::vector<Transform> ReadBones(const Reader &file, std::size_t at, bool majora) {
  file.Expect(at, "skl ");
  std::vector<Transform> bones(Counted(file.U32(at + 8U)));
  for (std::size_t index = 0; index < bones.size(); ++index) {
    const auto base = at + 0x10U + index * (majora ? 0x2CU : 0x28U);
    const auto parent = file.At<std::int16_t>(base + 2U);
    std::array<float, 9> v{};
    for (std::size_t value = 0; value < v.size(); ++value) v[value] = file.F32(base + 4U + value * 4U);
    const float cx = std::cos(v[3]), sx = std::sin(v[3]), cy = std::cos(v[4]), sy = std::sin(v[4]), cz = std::cos(v[5]), sz = std::sin(v[5]);
    Transform own;
    own.Turn = {cz * cy * v[0], (cz * sy * sx - sz * cx) * v[1], (cz * sy * cx + sz * sx) * v[2],
                sz * cy * v[0], (sz * sy * sx + cz * cx) * v[1], (sz * sy * cx - cz * sx) * v[2],
                -sy * v[0],     cy * sx * v[1],                  cy * cx * v[2]};
    own.Shift = {v[6], v[7], v[8]};
    if (parent < 0 || static_cast<std::size_t>(parent) >= index) {
      bones[index] = own;
      continue;
    }
    const auto &above = bones[static_cast<std::size_t>(parent)];
    auto &bone = bones[index];
    for (std::size_t row = 0; row < 3U; ++row)
      for (std::size_t column = 0; column < 3U; ++column)
        bone.Turn[row * 3U + column] = above.Turn[row * 3U] * own.Turn[column] + above.Turn[row * 3U + 1U] * own.Turn[3U + column] +
                                       above.Turn[row * 3U + 2U] * own.Turn[6U + column];
    bone.Shift = above.Point(own.Shift);
  }
  return bones;
}

std::array<float, 4> ReadColor(const Reader &file, std::size_t at) {
  std::array<float, 4> color{};
  for (std::size_t channel = 0; channel < 4U; ++channel) color[channel] = static_cast<float>(file.U8(at + channel)) / 255.0F;
  return color;
}

ColorStep::Operation OperationOf(std::uint16_t value) {
  using Operation = ColorStep::Operation;
  switch (value) {
  case 0x1E01U: return Operation::Replace;
  case 0x2100U: return Operation::Multiply;
  case 0x0104U: return Operation::Add;
  case 0x8574U: return Operation::AddSigned;
  case 0x8575U: return Operation::Mix;
  case 0x84E7U: return Operation::Subtract;
  case 0x6401U: return Operation::MultiplyAdd;
  case 0x6402U: return Operation::AddMultiply;
  default: throw std::runtime_error("the item model has an unknown colour recipe");
  }
}

ColorStep::Input InputOf(std::uint16_t source, std::uint16_t part, bool alpha) {
  using Source = ColorStep::Source;
  ColorStep::Input input;
  switch (source) {
  // The two results of the console's light: all of it is in the first here.
  case 0x8577U: case 0x6210U: input.From = Source::Vertex; break;
  case 0x8576U: input.From = Source::Constant; break;
  case 0x8578U: input.From = Source::Before; break;
  case 0x84C0U: input.From = Source::Texture0; break;
  case 0x84C1U: input.From = Source::Texture1; break;
  case 0x84C2U: input.From = Source::Texture2; break;
  default: input.From = Source::None; break;
  }
  input.Inverted = part == 0x301U || part == 0x303U || (part >= 0x8583U && part <= 0x8585U);
  if (part == 0x302U || part == 0x303U || alpha) input.Channel = 3;
  if (part >= 0x8580U && part <= 0x8585U) input.Channel = static_cast<std::int8_t>((part - 0x8580U) % 3U);
  return input;
}

constexpr std::size_t kStepSize = 0x28U;

std::vector<ModelMaterial> ReadMaterials(const Reader &file, std::size_t at, std::vector<std::array<std::uint32_t, 2>> &wraps, bool majora) {
  const std::size_t kMaterialSize = majora ? 0x16CU : 0x15CU;
  file.Expect(at, "mats");
  const auto count = Counted(file.U32(at + 8U));
  const auto steps = at + 12U + count * kMaterialSize;
  std::vector<ModelMaterial> materials(count);
  for (std::size_t index = 0; index < count; ++index) {
    const auto base = at + 12U + index * kMaterialSize;
    auto &material = materials[index];
    material.Lit = file.U8(base) != 0U || file.U8(base + 1U) != 0U;
    material.CullBack = file.U8(base + 4U) != 0U;
    const auto mappers = std::min<std::uint32_t>(file.U32(base + 8U), 3U);
    for (std::size_t unit = 0; unit < mappers; ++unit) {
      auto &mapping = material.Mappings[unit];
      const auto mapper = base + 0x10U + unit * 0x18U, coordinates = base + 0x58U + unit * 0x18U;
      mapping.Texture = file.At<std::int16_t>(mapper);
      mapping.Reflection = file.U8(coordinates + 2U) == 3U;
      mapping.Scale = {file.F32(coordinates + 4U), file.F32(coordinates + 8U)};
      mapping.Shift = {file.F32(coordinates + 0x10U), file.F32(coordinates + 0x14U)};
      if (mapping.Texture >= 0 && static_cast<std::size_t>(mapping.Texture) < wraps.size())
        wraps[static_cast<std::size_t>(mapping.Texture)] = {file.U16(mapper + 8U), file.U16(mapper + 0xAU)};
    }
    material.Ambient = ReadColor(file, base + 0xA4U);
    material.Diffuse = ReadColor(file, base + 0xA8U);
    const auto used = std::min<std::uint32_t>(file.U32(base + 0x120U), 6U);
    for (std::size_t step = 0; step < used; ++step) {
      const auto which = file.U16(base + 0x124U + step * 2U);
      if (which == 0xFFFFU) continue;
      const auto entry = steps + which * kStepSize;
      ColorStep made;
      made.Color = OperationOf(file.U16(entry));
      made.Alpha = OperationOf(file.U16(entry + 2U));
      made.ColorScale = static_cast<float>(file.U16(entry + 4U));
      made.AlphaScale = static_cast<float>(file.U16(entry + 6U));
      for (std::size_t input = 0; input < 3U; ++input) {
        made.Colors[input] = InputOf(file.U16(entry + 0xCU + input * 2U), file.U16(entry + 0x12U + input * 2U), false);
        made.Alphas[input] = InputOf(file.U16(entry + 0x18U + input * 2U), file.U16(entry + 0x1EU + input * 2U), true);
      }
      const auto constant = file.U32(entry + 0x24U);
      if (constant < 6U) made.Constant = ReadColor(file, base + 0xB4U + constant * 4U);
      material.Steps.push_back(made);
    }
    material.Cutout = file.U8(base + 0x130U) != 0U;
    material.CutoutBelow = static_cast<float>(file.U8(base + 0x131U)) / 255.0F;
    material.DepthWrite = file.U8(base + 0x135U) != 0U;
    if (file.U32(base + 0x138U) != 0U) {
      const auto source = file.U16(base + 0x13CU), destination = file.U16(base + 0x13EU);
      material.Mode = source == 0x306U ? ModelMaterial::Blend::Multiply : destination == 1U ? ModelMaterial::Blend::Add : ModelMaterial::Blend::Over;
    }
  }
  return materials;
}

struct Attribute {
  bool Used = false;
  std::uint32_t Offset = 0U, Type = 0U;
  float Scale = 1.0F;
  std::optional<std::array<float, 4>> Constant;
  std::size_t Base = 0U;
  void Read(const Reader &file, std::size_t vertex, std::span<float> out) const {
    if (!Used) return;
    for (std::size_t index = 0; index < out.size(); ++index)
      out[index] = Constant ? (*Constant)[index] : Scalar(file, Base + Offset, Type, vertex * out.size() + index) * Scale;
  }
};

} // namespace

std::vector<ArchivedModel> ModelsOfArchive(std::span<const std::uint8_t> archive) {
  const Reader file(archive);
  // Majora's archives name their files twice: the second has the ending.
  const bool majora = archive.size() > 3U && archive[0] == 'G';
  file.Expect(0U, majora ? std::string_view("GAR\x02", 4U) : std::string_view("ZAR\x01", 4U));
  const auto count = file.U16(0xAU);
  const auto names = file.U32(0x10U), places = file.U32(0x14U);
  const std::size_t entry = majora ? 12U : 8U;
  std::vector<ArchivedModel> models;
  for (std::size_t index = 0; index < count; ++index) {
    auto name = file.Text(file.U32(names + index * entry + entry - 4U));
    constexpr std::string_view ending = ".cmb";
    if (!name.ends_with(ending)) continue;
    name.resize(name.size() - ending.size());
    if (const auto folder = name.find_last_of("/\\"); folder != std::string::npos) name.erase(0, folder + 1U);
    models.push_back({std::move(name), file.Part(file.U32(places + index * 4U), file.U32(names + index * entry))});
  }
  return models;
}

namespace {
ModelPictures &Pictures() {
  static ModelPictures source;
  return source;
}

// Half as wide and high; what is clear gives no colour.
std::vector<std::uint8_t> Halved(const std::vector<std::uint8_t> &from, std::uint32_t width, std::uint32_t height) {
  std::vector<std::uint8_t> to(from.size() / 4U);
  for (std::uint32_t y = 0; y < height / 2U; ++y)
    for (std::uint32_t x = 0; x < width / 2U; ++x) {
      std::array<std::uint32_t, 3> color{};
      std::uint32_t alpha = 0U;
      for (std::uint32_t tap = 0; tap < 4U; ++tap) {
        const auto *texel = &from[(std::size_t(y * 2U + tap / 2U) * width + x * 2U + tap % 2U) * 4U];
        for (std::size_t channel = 0; channel < 3U; ++channel) color[channel] += std::uint32_t(texel[channel]) * texel[3];
        alpha += texel[3];
      }
      auto *out = &to[(std::size_t(y) * (width / 2U) + x) * 4U];
      for (std::size_t channel = 0; channel < 3U; ++channel) out[channel] = static_cast<std::uint8_t>(alpha == 0U ? 0U : color[channel] / alpha);
      out[3] = static_cast<std::uint8_t>(alpha / 4U);
    }
  return to;
}
} // namespace

void SetModelPictures(ModelPictures source) { Pictures() = std::move(source); }

PictureOfTexture FindModelPicture(const TextureOfModel &texture, std::uint32_t most) {
  if (!Pictures() || texture.Width == 0U || texture.Height == 0U || most == 0U) return {};
  auto picture = Pictures()(texture);
  if (!picture.Rgba8 || picture.Rgba8->size() != std::size_t(picture.Width) * picture.Height * 4U) return {};
  const auto times = picture.Width / texture.Width;
  if (times == 0U || picture.Width != texture.Width * times || picture.Height != texture.Height * times) return {};
  while (picture.Width > texture.Width * most && picture.Width % 2U == 0U && picture.Height % 2U == 0U) {
    picture.Rgba8 = std::make_shared<const std::vector<std::uint8_t>>(Halved(*picture.Rgba8, picture.Width, picture.Height));
    picture.Width /= 2U, picture.Height /= 2U;
  }
  return picture;
}

ItemModel ReadItemModel(std::span<const std::uint8_t> bytes) {
  const Reader file(bytes);
  file.Expect(0U, "cmb ");
  const bool majora = file.U32(8U) == kMajora;
  const std::size_t later = majora ? 4U : 0U; // one more chunk after the bones
  const auto bones = ReadBones(file, file.U32(0x24U), majora);
  const std::size_t textures = file.U32(0x2CU + later), shapes = file.U32(0x30U + later), data = file.U32(0x38U + later),
                    indices = file.U32(0x3CU + later), pixels = file.U32(0x40U + later);
  ItemModel model;
  file.Expect(textures, "tex ");
  std::vector<std::array<std::uint32_t, 2>> wraps(Counted(file.U32(textures + 8U)), {0x2901U, 0x2901U});
  model.Materials = ReadMaterials(file, file.U32(0x28U + later), wraps, majora);
  for (std::size_t index = 0; index < wraps.size(); ++index) {
    const auto entry = textures + 0xCU + index * 0x24U;
    const auto width = file.U16(entry + 8U), height = file.U16(entry + 0xAU);
    if (width == 0U || height == 0U || width > 1024U || height > 1024U) throw std::runtime_error("the item model has a texture without a size");
    std::vector<std::uint8_t> rgba8;
    std::string error;
    const auto format = NativeFormat(file.U16(entry + 0xCU), file.U16(entry + 0xEU));
    const auto native = file.Part(pixels + file.U32(entry + 0x10U), file.U32(entry));
    if (const auto size = NativeBytes(format, width, height); size != 0U && size <= native.size())
      if (const auto picture = FindModelPicture({format, width, height, native.first(size)}, 8U); picture.Rgba8) {
        ModelTexture texture{picture.Width, picture.Height, std::vector<float>(picture.Rgba8->size())};
        std::transform(picture.Rgba8->begin(), picture.Rgba8->end(), texture.Texels.begin(), [](std::uint8_t value) { return value / 255.0F; });
        model.Textures.push_back(std::move(texture));
        continue;
      }
    if (!Oot3d::Renderer::DecodePicaTextureRgba8(format, width, height, native, rgba8, &error) ||
        rgba8.size() != static_cast<std::size_t>(width) * height * 4U)
      throw std::runtime_error("the item model's texture cannot be read: " + error);
    model.Textures.push_back(Finer(rgba8, width, height, wraps[index][0], wraps[index][1]));
  }

  file.Expect(shapes, "sklm");
  file.Expect(data, "vatr");
  const std::size_t meshes = shapes + file.U32(shapes + 8U), list = shapes + file.U32(shapes + 0xCU);
  file.Expect(meshes, "mshs");
  file.Expect(list, "shp ");
  const auto shapeCount = Counted(file.U32(list + 8U));
  for (std::size_t mesh = 0, count = Counted(file.U32(meshes + 8U)); mesh < count; ++mesh) {
    const auto meshAt = meshes + 0x10U + mesh * (majora ? 0xCU : 4U);
    const auto shape = file.U16(meshAt);
    ModelPart part;
    part.Material = file.U8(meshAt + 2U);
    if (shape >= shapeCount || part.Material >= model.Materials.size()) throw std::runtime_error("the item model names a part it has not");
    const auto at = list + file.U16(list + 0x10U + shape * 2U);
    file.Expect(at, "sepd");
    const auto flags = file.U16(at + 0xAU), constants = file.U16(at + (majora ? 0x122U : 0x106U));
    std::array<Attribute, 4> attributes{}; // place, normal, colour, coordinates
    for (std::size_t which = 0; which < attributes.size(); ++which) {
      auto &attribute = attributes[which];
      const auto place = which + (majora && which >= 2U ? 1U : 0U); // tangents stand after the normals
      const auto entry = at + 0x24U + place * 0x1CU;
      attribute.Used = (flags & (1U << place)) != 0U;
      attribute.Offset = file.U32(entry);
      attribute.Scale = file.F32(entry + 4U);
      attribute.Type = file.U16(entry + 8U);
      if ((constants & (1U << place)) != 0U || file.U16(entry + 0xAU) != 0U)
        attribute.Constant = std::array{file.F32(entry + 0xCU), file.F32(entry + 0x10U), file.F32(entry + 0x14U), file.F32(entry + 0x18U)};
      attribute.Base = data + file.U32(data + 0x10U + place * 8U);
    }
    part.Colored = attributes[2].Used;
    for (std::size_t group = 0, groups = file.U16(at + 8U); group < groups; ++group) {
      const auto prms = at + file.U16(at + (majora ? 0x124U : 0x108U) + group * 2U);
      file.Expect(prms, "prms");
      const auto mode = file.U16(prms + 0xCU), boneCount = file.U16(prms + 0xEU);
      const auto boneList = prms + file.U32(prms + 0x10U), prm = prms + file.U32(prms + 0x14U);
      file.Expect(prm, "prm ");
      if (file.U32(prm + 8U) == 0U) continue;
      const auto type = file.U16(prm + 0x10U), entries = file.U16(prm + 0x14U), first = file.U16(prm + 0x16U);
      // A part that hangs on one bone is stored in that bone's own space.
      const Transform *bone = nullptr;
      if (mode == 0U && boneCount != 0U)
        if (const auto which = file.U16(boneList); which < bones.size()) bone = &bones[which];
      std::vector<std::uint32_t> known; // vertex of the file to vertex of this part, one more
      for (std::size_t index = 0; index + 2U < entries; index += 3U)
        for (std::size_t corner = 0; corner < 3U; ++corner) {
          const auto vertex = static_cast<std::uint32_t>(Scalar(file, indices + first * (type == kUnsignedByte && !majora ? 1U : 2U), type, index + corner));
          if (vertex >= known.size()) known.resize(vertex + 1U);
          if (known[vertex] == 0U) {
            ModelVertex made;
            attributes[0].Read(file, vertex, made.Position);
            attributes[1].Read(file, vertex, made.Normal);
            attributes[2].Read(file, vertex, made.Color);
            attributes[3].Read(file, vertex, made.Coordinates);
            if (bone != nullptr) made.Position = bone->Point(made.Position), made.Normal = bone->Direction(made.Normal);
            part.Vertices.push_back(made);
            known[vertex] = static_cast<std::uint32_t>(part.Vertices.size());
          }
          part.Triangles.push_back(known[vertex] - 1U);
        }
    }
    model.Parts.push_back(std::move(part));
  }
  return model;
}

namespace {

struct Color {
  float V[4];
};
inline Color operator+(Color a, const Color &b) { for (int i = 0; i < 4; ++i) a.V[i] += b.V[i]; return a; }
inline Color operator-(Color a, const Color &b) { for (int i = 0; i < 4; ++i) a.V[i] -= b.V[i]; return a; }
inline Color operator*(Color a, const Color &b) { for (int i = 0; i < 4; ++i) a.V[i] *= b.V[i]; return a; }
inline Color operator*(Color a, float b) { for (float &v : a.V) v *= b; return a; }
inline Color Whole(float value) { return {{value, value, value, value}}; }
inline Color Clamped(Color a) { for (float &v : a.V) v = v < 0.0F ? 0.0F : v > 1.0F ? 1.0F : v; return a; }

Color Sample(const ModelTexture &texture, float u, float v) {
  const float x = (u - std::floor(u)) * static_cast<float>(texture.Width) - 0.5F, y = (v - std::floor(v)) * static_cast<float>(texture.Height) - 0.5F;
  const float left = std::floor(x), top = std::floor(y);
  const float fx = x - left, fy = y - top;
  const auto wrap = [](float at, std::uint32_t size) {
    const auto whole = static_cast<std::int32_t>(at);
    return static_cast<std::size_t>(whole < 0 ? whole + static_cast<std::int32_t>(size) : whole >= static_cast<std::int32_t>(size) ? 0 : whole);
  };
  const auto x0 = wrap(left, texture.Width), x1 = wrap(left + 1.0F, texture.Width), y0 = wrap(top, texture.Height), y1 = wrap(top + 1.0F, texture.Height);
  const auto texel = [&](std::size_t tx, std::size_t ty) {
    Color color;
    std::memcpy(color.V, &texture.Texels[(ty * texture.Width + tx) * 4U], sizeof(color.V));
    return color;
  };
  return (texel(x0, y0) * (1.0F - fx) + texel(x1, y0) * fx) * (1.0F - fy) + (texel(x0, y1) * (1.0F - fx) + texel(x1, y1) * fx) * fy;
}

inline Color Applied(ColorStep::Operation operation, const std::array<Color, 3> &v) {
  using Operation = ColorStep::Operation;
  switch (operation) {
  case Operation::Replace: return v[0];
  case Operation::Multiply: return v[0] * v[1];
  case Operation::Add: return v[0] + v[1];
  case Operation::AddSigned: return v[0] + v[1] - Whole(0.5F);
  case Operation::Mix: return v[0] * v[2] + v[1] * (Whole(1.0F) - v[2]);
  case Operation::Subtract: return v[0] - v[1];
  case Operation::MultiplyAdd: return v[0] * v[1] + v[2];
  case Operation::AddMultiply: return Clamped(v[0] + v[1]) * v[2];
  }
  return v[0];
}

// What the steps ask for: the vertex colour, one constant, what came before
// and three textures, in the order of ColorStep::Source.
Color Mixed(const ModelMaterial &material, std::array<Color, 7> &from) {
  using Source = ColorStep::Source;
  auto &before = from[static_cast<std::size_t>(Source::Before)];
  before = from[static_cast<std::size_t>(Source::Vertex)];
  for (const auto &step : material.Steps) {
    std::memcpy(from[static_cast<std::size_t>(Source::Constant)].V, step.Constant.data(), sizeof(Color));
    const auto take = [&](const ColorStep::Input &input) {
      auto color = from[static_cast<std::size_t>(input.From)];
      if (input.Channel >= 0) color = Whole(color.V[input.Channel]);
      return input.Inverted ? Whole(1.0F) - color : color;
    };
    const auto color = Clamped(Applied(step.Color, {take(step.Colors[0]), take(step.Colors[1]), take(step.Colors[2])}) * step.ColorScale);
    const auto alpha = Clamped(Applied(step.Alpha, {take(step.Alphas[0]), take(step.Alphas[1]), take(step.Alphas[2])}) * step.AlphaScale);
    before = color;
    before.V[3] = alpha.V[3];
  }
  return before;
}

struct Corner {
  float X, Y, Depth, Near; // Near is one over the distance
  std::array<float, 3> Normal;
  std::array<float, 2> Coordinates;
  Color Tint;
};

// Two by two places of a pixel are asked whether a triangle covers them; its
// colour is worked out once.
constexpr int kSamples = 2;
constexpr float kEyeDistance = 5.0F; // in halves of the picture

struct Canvas {
  int Size = 0;
  std::vector<Color> Colors; // already times their alpha
  std::vector<float> Depths;
};

void DrawTriangle(Canvas &canvas, const ItemModel &model, const ModelMaterial &material, const std::array<const Corner *, 3> &corners, float seconds) {
  const auto &[a, b, c] = corners;
  const float area = (b->X - a->X) * (c->Y - a->Y) - (c->X - a->X) * (b->Y - a->Y);
  if (std::fabs(area) < 1.0e-6F || (material.CullBack && area > 0.0F)) return;
  const auto edge = static_cast<float>(canvas.Size - 1);
  const int left = static_cast<int>(std::clamp(std::floor(std::min({a->X, b->X, c->X})), 0.0F, edge));
  const int right = static_cast<int>(std::clamp(std::floor(std::max({a->X, b->X, c->X})), 0.0F, edge));
  const int top = static_cast<int>(std::clamp(std::floor(std::min({a->Y, b->Y, c->Y})), 0.0F, edge));
  const int bottom = static_cast<int>(std::clamp(std::floor(std::max({a->Y, b->Y, c->Y})), 0.0F, edge));
  const float whole = 1.0F / area;
  // The shares of b and c grow evenly over the picture.
  const float bx = (c->Y - a->Y) * whole, by = -(c->X - a->X) * whole, cx = -(b->Y - a->Y) * whole, cy = (b->X - a->X) * whole;
  std::array<Color, 7> from{};
  using Source = ColorStep::Source;
  for (int y = top; y <= bottom; ++y)
    for (int x = left; x <= right; ++x) {
      unsigned covered = 0U;
      std::array<float, kSamples * kSamples> depths{};
      float inB = 0.0F, inC = 0.0F, count = 0.0F;
      const auto first = static_cast<std::size_t>(y * canvas.Size + x) * depths.size();
      for (int sample = 0; sample < kSamples * kSamples; ++sample) {
        // A turned square, so that no steep or flat edge meets two at once.
        constexpr std::array<float, 4> sx{0.375F, 0.875F, 0.125F, 0.625F}, sy{0.125F, 0.375F, 0.625F, 0.875F};
        const auto which = static_cast<std::size_t>(sample);
        const float dx = static_cast<float>(x) + sx[which] - a->X, dy = static_cast<float>(y) + sy[which] - a->Y;
        const float shareB = dx * bx + dy * by, shareC = dx * cx + dy * cy;
        if (shareB < 0.0F || shareC < 0.0F || shareB + shareC > 1.0F) continue;
        const float depth = a->Depth + (b->Depth - a->Depth) * shareB + (c->Depth - a->Depth) * shareC;
        if (depth <= canvas.Depths[first + which]) continue;
        covered |= 1U << which;
        depths[which] = depth;
        inB += shareB, inC += shareC, count += 1.0F;
      }
      if (covered == 0U) continue;
      inB /= count, inC /= count;
      const float wa = (1.0F - inB - inC) * a->Near, wb = inB * b->Near, wc = inC * c->Near, all = 1.0F / (wa + wb + wc);
      const auto between = [&](float va, float vb, float vc) { return (va * wa + vb * wb + vc * wc) * all; };
      std::array<float, 3> normal{};
      for (std::size_t axis = 0; axis < 3U; ++axis) normal[axis] = between(a->Normal[axis], b->Normal[axis], c->Normal[axis]);
      const float length = std::sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
      if (length > 1.0e-6F) for (auto &value : normal) value /= length;
      auto &tint = from[static_cast<std::size_t>(Source::Vertex)];
      if (material.Lit) {
        // One light from the upper left, a little of it back from below.
        constexpr std::array<float, 3> light{-0.4472F, 0.6459F, 0.6186F};
        const float straight = std::max(0.0F, normal[0] * light[0] + normal[1] * light[1] + normal[2] * light[2]);
        const float strength = 0.18F + 0.64F * straight + 0.10F * std::max(0.0F, -normal[1]);
        for (std::size_t channel = 0; channel < 3U; ++channel) {
          // A material that asks for all the light keeps its shades.
          const float most = material.Ambient[channel] * 0.40F + material.Diffuse[channel] * 0.82F;
          tint.V[channel] = (material.Ambient[channel] * 0.40F + material.Diffuse[channel] * strength) / std::max(1.0F, most);
        }
        tint.V[3] = material.Diffuse[3];
      } else {
        for (std::size_t channel = 0; channel < 4U; ++channel) tint.V[channel] = between(a->Tint.V[channel], b->Tint.V[channel], c->Tint.V[channel]);
      }
      for (std::size_t unit = 0; unit < material.Mappings.size(); ++unit) {
        const auto &mapping = material.Mappings[unit];
        auto &color = from[static_cast<std::size_t>(Source::Texture0) + unit];
        if (mapping.Texture < 0 || static_cast<std::size_t>(mapping.Texture) >= model.Textures.size()) {
          color = Whole(1.0F);
          continue;
        }
        float u = mapping.Reflection ? normal[0] * 0.5F + 0.5F : between(a->Coordinates[0], b->Coordinates[0], c->Coordinates[0]);
        float v = mapping.Reflection ? normal[1] * 0.5F + 0.5F : between(a->Coordinates[1], b->Coordinates[1], c->Coordinates[1]);
        u = u * mapping.Scale[0] - mapping.Shift[0];
        v = v * mapping.Scale[1] + mapping.Shift[1];
        if (unit == 1U) v -= model.Rising * seconds;
        color = Sample(model.Textures[static_cast<std::size_t>(mapping.Texture)], u, 1.0F - v);
      }
      auto color = Mixed(material, from);
      if (material.Cutout && color.V[3] <= material.CutoutBelow) continue;
      const float alpha = color.V[3];
      for (std::size_t sample = 0; sample < depths.size(); ++sample) {
        if ((covered & (1U << sample)) == 0U) continue;
        auto &under = canvas.Colors[first + sample];
        switch (material.Mode) {
        case ModelMaterial::Blend::None:
          under = color;
          under.V[3] = 1.0F;
          break;
        case ModelMaterial::Blend::Over: {
          auto over = color * alpha;
          over.V[3] = alpha;
          under = over + under * (1.0F - alpha);
          break;
        }
        case ModelMaterial::Blend::Add: {
          // Light alone covers what lies behind as far as it is bright.
          const auto light = color * alpha;
          const float bright = std::min(1.0F, std::max({light.V[0], light.V[1], light.V[2]}));
          const float cover = under.V[3] + (1.0F - under.V[3]) * bright;
          under = Clamped(under + light);
          under.V[3] = cover;
          break;
        }
        case ModelMaterial::Blend::Multiply: {
          const float dark = 1.0F - std::max({color.V[0], color.V[1], color.V[2]});
          const float cover = under.V[3] + (1.0F - under.V[3]) * dark;
          under = under * color;
          under.V[3] = cover;
          break;
        }
        }
        if (material.DepthWrite) canvas.Depths[first + sample] = depths[sample];
      }
    }
}

} // namespace

ModelPicture DrawItemModels(std::span<const ItemModel> models, std::uint32_t size, const ModelPose &pose) {
  ModelPicture picture{size, std::vector<std::uint8_t>(static_cast<std::size_t>(size) * size * 4U)};
  std::array<float, 3> low{}, high{};
  bool any = false;
  for (const auto &model : models)
    for (const auto &part : model.Parts)
      for (const auto &vertex : part.Vertices)
        for (std::size_t axis = 0; axis < 3U; ++axis) {
          low[axis] = any || axis != 0U ? std::min(low[axis], vertex.Position[axis]) : vertex.Position[axis];
          high[axis] = any || axis != 0U ? std::max(high[axis], vertex.Position[axis]) : vertex.Position[axis];
          if (axis == 0U && !any) low = high = vertex.Position, any = true;
        }
  if (!any || size == 0U) return picture;
  const std::array<float, 3> middle{(low[0] + high[0]) * 0.5F, (low[1] + high[1]) * 0.5F, (low[2] + high[2]) * 0.5F};
  const float ct = std::cos(pose.Tilt), st = std::sin(pose.Tilt), cy = std::cos(pose.Turn), sy = std::sin(pose.Turn);
  // As wide and as high as it gets on its way around.
  float reach = 1.0e-6F;
  for (const auto &model : models)
    for (const auto &part : model.Parts)
      for (const auto &vertex : part.Vertices) {
        const float x = vertex.Position[0] - middle[0], y = vertex.Position[1] - middle[1], z = vertex.Position[2] - middle[2];
        const float around = std::sqrt(x * x + z * z);
        reach = std::max({reach, around, std::fabs(y) * ct + around * st});
      }
  const float half = static_cast<float>(size) * 0.5F, scale = 0.92F / reach;

  Canvas canvas;
  canvas.Size = static_cast<int>(size);
  const auto samples = static_cast<std::size_t>(size) * size * kSamples * kSamples;
  canvas.Colors.assign(samples, Color{});
  canvas.Depths.assign(samples, -std::numeric_limits<float>::max());
  std::vector<Corner> corners;
  for (const bool clear : {false, true})
    for (const auto &model : models)
      for (const auto &part : model.Parts) {
        const auto &material = model.Materials[part.Material];
        if ((material.Mode != ModelMaterial::Blend::None) != clear) continue;
        const float turnCos = model.Upright ? 1.0F : cy, turnSin = model.Upright ? 0.0F : sy;
        const float tiltCos = model.Upright ? 1.0F : ct, tiltSin = model.Upright ? 0.0F : st;
        const auto turned = [&](float x, float y, float z) {
          const float across = x * turnCos + z * turnSin, along = z * turnCos - x * turnSin;
          return std::array<float, 3>{across, y * tiltCos - along * tiltSin, y * tiltSin + along * tiltCos};
        };
        corners.clear();
        for (const auto &vertex : part.Vertices) {
          const auto place = turned((vertex.Position[0] - middle[0]) * scale, (vertex.Position[1] - middle[1]) * scale, (vertex.Position[2] - middle[2]) * scale);
          const float near = 1.0F / (kEyeDistance - place[2]);
          // What stands in the middle keeps its size.
          const float zoom = kEyeDistance * near * half * 0.93F;
          Corner corner{half + place[0] * zoom, half - place[1] * zoom, near, near, turned(vertex.Normal[0], vertex.Normal[1], vertex.Normal[2]), vertex.Coordinates, {}};
          const auto &tint = part.Colored ? vertex.Color : material.Diffuse;
          std::copy(tint.begin(), tint.end(), corner.Tint.V);
          corners.push_back(corner);
        }
        for (std::size_t index = 0; index + 2U < part.Triangles.size(); index += 3U)
          DrawTriangle(canvas, model, material, {&corners[part.Triangles[index]], &corners[part.Triangles[index + 1U]], &corners[part.Triangles[index + 2U]]}, pose.Seconds);
      }
  constexpr std::size_t kPerPixel = kSamples * kSamples;
  for (std::size_t pixel = 0; pixel < static_cast<std::size_t>(size) * size; ++pixel) {
    auto sum = canvas.Colors[pixel * kPerPixel];
    for (std::size_t sample = 1; sample < kPerPixel; ++sample) sum = sum + canvas.Colors[pixel * kPerPixel + sample];
    const float alpha = sum.V[3] / static_cast<float>(kPerPixel);
    if (alpha <= 0.0F) continue;
    auto *out = &picture.Rgba8[pixel * 4U];
    for (std::size_t channel = 0; channel < 3U; ++channel)
      out[channel] = static_cast<std::uint8_t>(std::min(255.0F, sum.V[channel] / sum.V[3] * 255.0F + 0.5F));
    out[3] = static_cast<std::uint8_t>(std::min(255.0F, alpha * 255.0F + 0.5F));
  }
  // The colour goes on one pixel past the edge, for the filter to find there.
  const auto wide = static_cast<std::ptrdiff_t>(size) * 4;
  for (std::ptrdiff_t y = 1; y + 1 < static_cast<std::ptrdiff_t>(size); ++y)
    for (std::ptrdiff_t x = 1; x + 1 < static_cast<std::ptrdiff_t>(size); ++x) {
      auto *out = picture.Rgba8.data() + y * wide + x * 4;
      if (out[3] != 0U) continue;
      for (const auto beside : {std::ptrdiff_t{-4}, std::ptrdiff_t{4}, -wide, wide})
        if (out[beside + 3] != 0U) {
          std::copy_n(out + beside, 3, out);
          break;
        }
    }
  return picture;
}

namespace {

constexpr std::string_view kBottle = "_zelda_gi_bottle";
constexpr float kAside = -0.45F; // a quarter view from the left
constexpr auto kRecipes = std::to_array<ItemModelRecipe>({
    {0x00, "stick", {"zelda_gi_stick"}, kAside},
    {0x01, "nuts", {"zelda_gi_nuts"}, kAside},
    {0x02, "bomb_1", {"zelda_gi_bomb_1"}, kAside},
    {0x03, "bow", {"zelda_gi_bow"}, kAside},
    {0x04, "fire_arrow", {"zelda_gi_fire_arrow_menu"}, kAside},
    {0x05, "goddess", {"zelda_gi_goddess_0"}, kAside},
    {0x06, "pachinko", {"zelda_gi_pachinko"}, kAside},
    {0x07, "ocarina_0", {"zelda_gi_ocarina_0_menu"}, kAside},
    {0x08, "ocarina", {"zelda_gi_ocarina"}, kAside},
    {0x09, "bomb_2", {"zelda_gi_bomb_2"}, kAside},
    {0x0A, "hookshot", {"zelda_gi_hookshot_0"}, kAside},
    {0x0B, "hookshot", {"zelda_gi_hookshot_1"}, kAside},
    {0x0C, "ice_arrow", {"zelda_gi_ice_arrow_menu"}, kAside},
    {0x0D, "goddess", {"zelda_gi_goddess_1"}, kAside},
    {0x0E, "boomerang", {"zelda_gi_boomerang"}, kAside},
    {0x0F, "glasses", {"zelda_gi_glasses"}, kAside},
    {0x10, "bean", {"zelda_gi_bean"}, kAside},
    {0x11, "hammer", {"zelda_gi_hammer"}, kAside},
    {0x12, "light_arrow", {"zelda_gi_light_arrow_menu"}, kAside},
    {0x13, "goddess", {"zelda_gi_goddess_2"}, kAside},
    {0x14, "bottle", {"zelda_gi_bottle"}, kAside},
    {0x15, "m_liquid", {"zelda_gi_liquid_0_menu"}, kAside},
    {0x16, "m_liquid", {"zelda_gi_liquid_1_menu"}, kAside},
    {0x17, "m_liquid", {"zelda_gi_liquid_2_menu"}, kAside},
    {0x18, "soul", {kBottle, "zelda_gi_soul_eff_menu"}, kAside},
    {0x19, "fish", {"zelda_gi_fish_menu"}, kAside},
    {0x1A, "milk", {"zelda_gi_milk"}, kAside},
    {0x1B, "bottle_letter", {"zelda_gi_bottle_letter"}, kAside},
    {0x1C, "fire", {kBottle, "zelda_gi_fire_eff_menu"}, kAside},
    {0x1D, "insect", {"zelda_gi_insect_menu"}, kAside},
    {0x1E, "bigghost", {kBottle, "zelda_gi_bigghost_eff_menu"}, kAside},
    {0x1F, "milk_2", {"zelda_gi_milk_2_menu"}, kAside},
    {0x20, "ghost", {kBottle, "zelda_gi_ghost_ef"}, kAside},
    {0x21, "egg", {"zelda_gi_egg"}, kAside},
    {0x22, "niwatori", {"zelda_gi_niwatori_0"}, kAside},
    {0x23, "letter", {"zelda_gi_letter"}, kAside},
    {0x24, "ki_tan_mask", {"zelda_gi_ki_tan_mask"}, kAside},
    {0x25, "skj_mask", {"zelda_gi_skj_mask"}, kAside},
    {0x26, "redead_mask", {"zelda_gi_redead_mask"}, kAside},
    {0x27, "rabit_mask", {"zelda_gi_rabit_mask"}, kAside},
    {0x28, "golonmask", {"zelda_gi_golonmask"}, kAside},
    {0x29, "zoramask", {"zelda_gi_zoramask"}, kAside},
    {0x2A, "gerudomask", {"zelda_gi_gerudomask"}, kAside},
    {0x2B, "truth_mask", {"zelda_gi_truth_mask"}, kAside},
    {0x2C, "soldout", {"zelda_gi_soldout"}, 0.0F, true},
    {0x2D, "egg", {"zelda_gi_egg"}, kAside},
    {0x2E, "niwatori", {"zelda_gi_niwatori_0"}, kAside},
    {0x2F, "niwatori", {"zelda_gi_niwatori_1"}, kAside},
    {0x30, "mushroom", {"zelda_gi_mushroom"}, kAside},
    {0x31, "powder", {"zelda_gi_powder"}, kAside},
    {0x32, "saw", {"zelda_gi_saw"}, kAside},
    {0x33, "brokensword", {"zelda_gi_brokensword_1_menu"}, kAside},
    {0x34, "prescription", {"zelda_gi_prescription"}, kAside},
    {0x35, "frog", {"zelda_gi_frog"}, kAside},
    {0x36, "eye_lotion", {"zelda_gi_eye_lotion"}, kAside},
    {0x37, "ticketstone", {"zelda_gi_ticketstone"}, kAside},
    {0x38, "fire_arrow", {"zelda_gi_fire_arrow_menu"}, kAside},
    {0x39, "ice_arrow", {"zelda_gi_ice_arrow_menu"}, kAside},
    {0x3A, "light_arrow", {"zelda_gi_light_arrow_menu"}, kAside},
    {0x47, "dekupouch", {"zelda_gi_dekupouch_0"}, kAside},
    {0x48, "dekupouch", {"zelda_gi_dekupouch_1"}, kAside},
    {0x49, "dekupouch", {"zelda_gi_dekupouch_2"}, kAside},
    {0x4A, "arrowcase", {"zelda_gi_arrowcase_0"}, kAside},
    {0x4B, "arrowcase", {"zelda_gi_arrowcase_1"}, kAside},
    {0x4C, "arrowcase", {"zelda_gi_arrowcase_2_menu"}, kAside},
    {0x4D, "bombpouch", {"zelda_gi_bombpouch_0"}, kAside},
    {0x4E, "bombpouch", {"zelda_gi_bombpouch_1"}, kAside},
    {0x4F, "bombpouch", {"zelda_gi_bombpouch_2"}, kAside},
    {0x50, "bracelet", {"zelda_gi_bracelet"}, kAside},
    {0x51, "gloves", {"zelda_gi_gloves_0"}, kAside},
    {0x52, "gloves", {"zelda_gi_gloves_1"}, kAside},
    {0x53, "scale", {"zelda_gi_scale_0"}, kAside},
    {0x54, "scale", {"zelda_gi_scale_1"}, kAside},
    {0x56, "purse", {"zelda_gi_purse_0"}, kAside},
    {0x57, "purse", {"zelda_gi_purse_1"}, kAside},
    {0x66, "medal", {"zelda_gi_medal_1"}, kAside},
    {0x67, "medal", {"zelda_gi_medal_2"}, kAside},
    {0x68, "medal", {"zelda_gi_medal_3"}, kAside},
    {0x69, "medal", {"zelda_gi_medal_4"}, kAside},
    {0x6A, "medal", {"zelda_gi_medal_5"}, kAside},
    {0x6B, "medal", {"zelda_gi_medal_0"}, kAside},
    {0x6C, "jade", {"zelda_gi_jewel_0_menu"}, kAside},
    {0x6D, "ruby", {"zelda_gi_jewel_1_menu"}, kAside},
    {0x6E, "sapphire", {"zelda_gi_jewel_2_menu"}, kAside},
    {0x70, "gerudo", {"zelda_gi_gerudo"}, kAside},
    {0x71, "sutaru", {"gi_sutaru_coin_model"}, kAside},
    {0x72, "hearts", {"zelda_gi_hearts_0"}, kAside},
    {0x73, "hearts", {"zelda_gi_hearts_1"}, kAside},
});

} // namespace

std::span<const ItemModelRecipe> ItemModelRecipes() noexcept { return kRecipes; }

const ItemModelRecipe *RecipeOfItem(std::uint8_t item) noexcept {
  const auto found = std::lower_bound(kRecipes.begin(), kRecipes.end(), item, [](const ItemModelRecipe &recipe, std::uint8_t value) { return recipe.Item < value; });
  return found != kRecipes.end() && found->Item == item ? &*found : nullptr;
}

float TurnAfter(const ItemModelRecipe &recipe, float seconds) noexcept {
  constexpr float kWhole = 6.2831853F;
  if (recipe.Sways) return recipe.Turn + 0.55F * std::sin(seconds * kWhole / 6.0F);
  // It starts from rest and then keeps its pace, ten seconds for a turn.
  constexpr float kStart = 0.8F;
  const float gone = seconds < kStart ? seconds * seconds / (2.0F * kStart) : seconds - kStart * 0.5F;
  return std::remainder(recipe.Turn + gone * kWhole / 10.0F, kWhole);
}

} // namespace Oot3dNativeGame::Play
