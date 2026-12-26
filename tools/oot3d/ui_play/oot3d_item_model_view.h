#pragma once

// The item that turns in the pause menu: loads its models and draws them on a
// thread of its own, one picture ahead of the frame that shows it.

#include "oot3d_item_model.h"
#include "oot3d_n64_ui_renderer.h"

#include <condition_variable>
#include <functional>
#include <map>
#include <mutex>
#include <thread>

namespace Oot3dNativeGame::Play {

inline constexpr std::string_view kItemModelTexture = "menu/item-model";

class ItemModelView {
public:
  // Reads "zelda_gi_<name>.zar" of the game; empty when it is not there.
  // Called on the drawing thread.
  using Source = std::function<std::vector<std::uint8_t>(const std::string &name)>;

  ItemModelView() = default;
  ~ItemModelView();
  ItemModelView(const ItemModelView &) = delete;
  ItemModelView &operator=(const ItemModelView &) = delete;

  void SetSource(Source source) { mSource = std::move(source); }
  // Another game's items: its models and how the first is turned. Called on
  // the drawing thread, once for each item.
  struct Loaded {
    std::vector<ItemModel> Models;
    float Turn = 0.0F;
  };
  using Loader = std::function<Loaded(std::uint8_t item)>;
  void SetLoader(Loader loader) { mLoader = std::move(loader); }

  enum class State : std::uint8_t {
    None,    // no model: its flat picture stands in
    Loading, // in a moment
    Ready,
  };
  // Once per presented frame, with the item to show (none without one) and
  // the size of its picture in pixels.
  State Show(std::optional<std::uint8_t> item, std::uint32_t size, float seconds);
  // The picture of the item last shown, under kItemModelTexture.
  bool Resolve(oot3d::ui::UiTexturePixels &pixels) const;

private:
  struct Order {
    const ItemModelRecipe *Recipe = nullptr;
    std::uint32_t Size = 0U;
    float Seconds = 0.0F;
    bool operator==(const Order &) const = default;
  };
  void Work();
  [[nodiscard]] const Loaded &Load(const ItemModelRecipe &recipe);
  [[nodiscard]] const ItemModelRecipe *Subject(std::uint8_t item);

  Source mSource;
  Loader mLoader;
  // Of the frames.
  std::map<std::uint8_t, ItemModelRecipe> mSubjects; // of the loader
  const ItemModelRecipe *mShown = nullptr;
  float mSeconds = 0.0F, mSinceOrder = 0.0F;
  ModelPicture mPicture;
  const ItemModelRecipe *mPictured = nullptr;
  std::uint64_t mVersion = 0U;
  // Between them and the thread.
  std::mutex mMutex;
  std::condition_variable mWake;
  bool mStop = false, mOrdered = false, mFinished = false;
  Order mOrder, mDone;
  ModelPicture mDrawn;
  std::thread mThread;
  // Of the thread.
  std::map<const ItemModelRecipe *, Loaded> mLoaded;
};

} // namespace Oot3dNativeGame::Play
