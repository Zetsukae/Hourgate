#pragma once

// The modern controls and the play screens of Majora's Mask 3D: maps the pad,
// opens and drives the bars, the pause menu and draws the item and mask slots.

#include "mm3d_play_catalogue.h"
#include "mm3d_play_icons.h"
#include "mm3d_play_texts.h"
#include "oot3d_native_control_config.h"
#include "triaevum_title_play.h"

#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <thread>

namespace Oot3dNativeGame {
class NativeA32Memory;
}

namespace Oot3dNativeGame::Mm3dPlay {

// What the save and the play state say, for the screens.
bool ReadState(NativeA32Memory &memory, State *state);

// The volume of each of the game's music players; below zero: it was silent.
using MusicVolumes = std::array<float, 5>;

class PlayRuntime final : public TitlePlayUi {
public:
  ~PlayRuntime() override;

  void Load(FileReader read, std::uint8_t systemLanguage) override;
  void Prepare(FileReader read, std::uint8_t systemLanguage, std::function<std::vector<std::uint8_t>()> plates) override;
  bool Update(NativeA32Process &process, NativeA32InputFrame &frame, std::uint32_t returnAddress, Outcome *outcome,
              std::string *error) override;
  [[nodiscard]] Play::Cinematic Cinematic(NativeA32Memory &memory) const override;
  void HideScene(bool hidden) override {
    mHidden = hidden;
    if (!hidden) mScript = mScriptFrame = 0U;
  }
  void LeaveOutFrames(NativeA32Memory &memory) override;
  // Drawing also tells the game which actors are near enough to act, so a
  // hidden scene is still drawn now and then.
  [[nodiscard]] bool LeavesOutDrawing() { return mHidden && Play::LeavesOutHiddenDrawing(mHiddenDrawings); }
  void Advance(float seconds) override { mUi.Advance(seconds, mState); }
  [[nodiscard]] bool Paused() const override { return mUi.Drawn() == Play::Screen::Pause; }
  [[nodiscard]] std::optional<std::uint8_t> DescribedItem() const override { return mUi.DescribedItem(mState); }
  void CompleteLook(Play::Look &look) const override;
  // Which button does what the word on the action button says; the ring shows it.
  [[nodiscard]] NativeControlAction WordButton() const;
  [[nodiscard]] Play::ItemModelView::Loaded Models(std::uint8_t item) const override;
  [[nodiscard]] std::string Texture() const override { return std::string(kIconSheet); }
  bool Resolve(oot3d::ui::UiTexturePixels &pixels) override;
  void Append(std::vector<oot3d::ui::UiPrimitive> &output, const Play::Look &look, float width, float height,
              bool hudVisible) const override;

private:
  struct Link;
  bool Flip(NativeA32Process &process, const Link &link, std::uint32_t returnAddress, std::string *error);
  bool Move(NativeA32Process &process, NativeA32InputFrame &frame, const Link &link, std::uint32_t raw, std::uint32_t fresh,
            std::uint32_t returnAddress, std::string *error);
  void AppendSlots(std::vector<oot3d::ui::UiPrimitive> &output, const Play::Look &look, float width) const;

  Play::PlayUi mUi;
  State mState;
  Texts mTexts;
  FileReader mRead;
  std::thread mPainter;
  std::mutex mSheetMutex;
  IconSheet mSheet;
  std::uint64_t mSheetVersion = 0U;

  float mHudAlpha = 0.0F; // of the slots; the game fades its buttons
  bool mHidden = false;
  std::uint32_t mHiddenDrawings = 0U;
  // Of the scene that is skipped: its script, its frame when last seen, and
  // the frames on which something begins or ends.
  std::uint32_t mScript = 0U, mScriptFrame = 0U;
  std::vector<std::uint16_t> mStops;
  bool mHisToMove = false; // the player moved Link at the last refresh
  bool mHolding = false;  // the world stands still for a screen of ours
  std::uint32_t mPrevious = 0U, mReleaseButtons = 0U, mMoveButtons = 0U;
  bool mReleaseZl = false, mReleaseZr = false;
  std::uint32_t mInPlay = 0U, mItemsHeld = 0U, mMasksHeld = 0U;
  std::uint32_t mMoveAsked = 0U, mTargetHeld = 0U, mStrike = 0U, mShieldDown = 0U;
  std::uint32_t mFlips = 0U; // the two take turns
  bool mAskedRoll = false, mSprint = false, mDoes = false;
  std::uint16_t mWord = 0U;
  bool mMusicLow = false;
  MusicVolumes mMusicVolumes{}; // before the pause menu
  std::uint32_t mMaskPress = 0U; // refreshes until the mask's button is let go of
};

} // namespace Oot3dNativeGame::Mm3dPlay
