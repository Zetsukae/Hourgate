#include "oot3d_item_model_view.h"

#include <algorithm>
#include <exception>

namespace Oot3dNativeGame::Play {

ItemModelView::~ItemModelView() {
  {
    const std::scoped_lock lock(mMutex);
    mStop = true;
  }
  mWake.notify_all();
  if (mThread.joinable()) mThread.join();
}

const ItemModelRecipe *ItemModelView::Subject(std::uint8_t item) {
  if (!mLoader) return mSource ? RecipeOfItem(item) : nullptr;
  const auto [entry, fresh] = mSubjects.try_emplace(item);
  if (fresh) entry->second.Item = item;
  return &entry->second;
}

ItemModelView::State ItemModelView::Show(std::optional<std::uint8_t> item, std::uint32_t size, float seconds) {
  const auto *recipe = item ? Subject(*item) : nullptr;
  const bool changed = recipe != mShown;
  mShown = recipe;
  if (recipe == nullptr) return State::None;
  if (changed) mSeconds = 0.0F;
  // A new one stands still until its first picture is there.
  else if (mPictured == recipe) mSeconds += seconds;
  mSinceOrder += seconds;
  size = std::clamp<std::uint32_t>(size, 64U, 1024U);

  bool taken = false;
  {
    const std::scoped_lock lock(mMutex);
    if (mFinished) {
      mFinished = false;
      if (mDone.Recipe == recipe) {
        std::swap(mPicture, mDrawn);
        taken = true;
      }
    }
    // A hundred pictures a second are enough for so slow a turn.
    constexpr float kEvery = 0.0095F;
    if (changed || (!mOrdered && mSinceOrder >= kEvery)) {
      mOrder = {recipe, size, mSeconds};
      mOrdered = true;
      mSinceOrder = 0.0F;
      if (!mThread.joinable()) mThread = std::thread([this] { Work(); });
      mWake.notify_one();
    }
  }
  if (taken) {
    mPictured = recipe;
    ++mVersion;
  }
  if (mPictured != recipe) return State::Loading;
  return mPicture.Rgba8.empty() ? State::None : State::Ready;
}

bool ItemModelView::Resolve(oot3d::ui::UiTexturePixels &pixels) const {
  if (mPicture.Rgba8.empty()) return false;
  pixels.width = pixels.height = static_cast<std::uint16_t>(mPicture.Size);
  pixels.live_version = mVersion;
  pixels.rgba8 = mPicture.Rgba8;
  return true;
}

const ItemModelView::Loaded &ItemModelView::Load(const ItemModelRecipe &recipe) {
  const auto [entry, fresh] = mLoaded.try_emplace(&recipe);
  if (!fresh) return entry->second;
  try {
    if (mLoader) {
      entry->second = mLoader(recipe.Item);
      return entry->second;
    }
    const auto archive = mSource("zelda_gi_" + std::string(recipe.Archive) + ".zar");
    const auto files = ModelsOfArchive(archive);
    std::vector<ItemModel> models;
    for (const auto name : recipe.Models) {
      if (name.empty()) continue;
      const auto file = std::find_if(files.begin(), files.end(), [&](const ArchivedModel &model) { return model.Name == name; });
      if (file == files.end()) return entry->second;
      models.push_back(ReadItemModel(file->Bytes));
      if (models.size() < 2U) continue;
      models.back().Upright = true;
      models.back().Rising = 0.6F;
    }
    entry->second = {std::move(models), recipe.Turn};
  } catch (const std::exception &) {
    // Another game's file, or a changed one: the flat picture stands in.
  }
  return entry->second;
}

void ItemModelView::Work() {
  std::unique_lock lock(mMutex);
  while (true) {
    mWake.wait(lock, [this] { return mStop || mOrdered; });
    if (mStop) return;
    const auto order = mOrder;
    mOrdered = false;
    lock.unlock();
    const auto &[models, turn] = Load(*order.Recipe);
    auto recipe = *order.Recipe;
    recipe.Turn = turn;
    ModelPicture picture;
    if (!models.empty()) picture = DrawItemModels(models, order.Size, {TurnAfter(recipe, order.Seconds), 0.22F, order.Seconds});
    lock.lock();
    mDrawn = std::move(picture);
    mDone = order;
    mFinished = true;
  }
}

} // namespace Oot3dNativeGame::Play
