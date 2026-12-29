#pragma once

// The game's own three-dimensional item models (/actor/zelda_gi_*.zar), read
// and drawn for the pause menu: what stands beside an item's name turns there
// instead of lying flat. The models are the player's own game's; this part
// only knows their format. It draws on the processor, a few hundred
// triangles in a small picture, so that it needs nothing of the renderer.

#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <functional>
#include <memory>
#include <vector>

namespace Oot3dNativeGame::Play {

// The files of an archive that are models, by name without folder or ending.
struct ArchivedModel {
  std::string Name;
  std::span<const std::uint8_t> Bytes;
};
[[nodiscard]] std::vector<ArchivedModel> ModelsOfArchive(std::span<const std::uint8_t> archive);

// One texture, four times its size, with smooth steps between its texels.
struct ModelTexture {
  std::uint32_t Width = 0U, Height = 0U;
  std::vector<float> Texels; // red, green, blue, alpha
};

// A step of the material's colour recipe.
struct ColorStep {
  enum class Source : std::uint8_t { Vertex, Constant, Before, Texture0, Texture1, Texture2, None };
  enum class Operation : std::uint8_t { Replace, Multiply, Add, AddSigned, Mix, Subtract, MultiplyAdd, AddMultiply };
  struct Input {
    Source From = Source::None;
    std::int8_t Channel = -1; // one channel for all, or the colour itself
    bool Inverted = false;
  };
  Operation Color = Operation::Replace, Alpha = Operation::Replace;
  float ColorScale = 1.0F, AlphaScale = 1.0F;
  std::array<Input, 3> Colors{}, Alphas{};
  std::array<float, 4> Constant{1, 1, 1, 1};
};

struct ModelMaterial {
  struct Mapping {
    int Texture = -1;
    bool Reflection = false; // looked up by the normal, not by the model's own coordinates
    std::array<float, 2> Scale{1, 1}, Shift{0, 0};
  };
  enum class Blend : std::uint8_t { None, Over, Add, Multiply };
  bool Lit = false, CullBack = true, DepthWrite = true, Cutout = false;
  float CutoutBelow = 0.0F;
  Blend Mode = Blend::None;
  std::array<float, 4> Ambient{}, Diffuse{1, 1, 1, 1};
  std::array<Mapping, 3> Mappings{};
  std::vector<ColorStep> Steps;
};

struct ModelVertex {
  std::array<float, 3> Position{}, Normal{0, 0, 1};
  std::array<float, 2> Coordinates{};
  std::array<float, 4> Color{1, 1, 1, 1};
};

struct ModelPart {
  std::size_t Material = 0U;
  bool Colored = false; // its vertices carry colours
  std::vector<ModelVertex> Vertices;
  std::vector<std::uint32_t> Triangles;
};

struct ItemModel {
  std::vector<ModelTexture> Textures;
  std::vector<ModelMaterial> Materials;
  std::vector<ModelPart> Parts;
  // Faces the eye and does not turn: a flame in a bottle.
  bool Upright = false;
  // How fast its second texture runs upwards, in textures a second.
  float Rising = 0.0F;
};

// Another picture for a texture of the models, any whole number of times its
// size; empty without one. Asked on the threads that read the models. Set
// before the first model is read.
struct TextureOfModel {
  std::uint8_t Format = 0U;
  std::uint16_t Width = 0U, Height = 0U;
  std::span<const std::uint8_t> Bytes; // as the file has it
};
struct PictureOfTexture {
  std::uint32_t Width = 0U, Height = 0U;
  std::shared_ptr<const std::vector<std::uint8_t>> Rgba8;
};
using ModelPictures = std::function<PictureOfTexture(const TextureOfModel &)>;
void SetModelPictures(ModelPictures source);
// The picture of that texture at most `most` times its size.
[[nodiscard]] PictureOfTexture FindModelPicture(const TextureOfModel &texture, std::uint32_t most);

// Throws std::runtime_error for what is not such a model.
[[nodiscard]] ItemModel ReadItemModel(std::span<const std::uint8_t> file);

struct ModelPicture {
  std::uint32_t Size = 0U;
  std::vector<std::uint8_t> Rgba8; // straight alpha
};
struct ModelPose {
  float Turn = 0.0F;    // radians around the upright axis
  float Tilt = 0.22F;   // radians seen from above
  float Seconds = 0.0F; // for what runs
};
// The models of one item, in the same space, in a square picture. The size of
// what is drawn does not change as it turns.
[[nodiscard]] ModelPicture DrawItemModels(std::span<const ItemModel> models, std::uint32_t size, const ModelPose &pose);

// Which models show an item, and how it stands; nullptr without one.
struct ItemModelRecipe {
  std::uint8_t Item = 0U;
  std::string_view Archive;                // the name between "zelda_gi_" and ".zar"
  std::array<std::string_view, 2> Models{}; // the second is the flame of a bottle
  float Turn = 0.0F;                       // as it is first seen
  bool Sways = false;                      // it has no back worth seeing
};
[[nodiscard]] const ItemModelRecipe *RecipeOfItem(std::uint8_t item) noexcept;
[[nodiscard]] std::span<const ItemModelRecipe> ItemModelRecipes() noexcept;
// Where a model stands after so many seconds.
[[nodiscard]] float TurnAfter(const ItemModelRecipe &recipe, float seconds) noexcept;

} // namespace Oot3dNativeGame::Play
