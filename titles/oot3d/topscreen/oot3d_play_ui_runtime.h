#pragma once

// The modern controls in the running game: turns a two-stick pad's buttons
// into the console's, opens the play screens (ui_play) and carries out what
// they ask for. All guest memory of the feature is read and written here.

#include "oot3d_message_layout.h"
#include "oot3d_native_a32_input.h"
#include "oot3d_play_ui.h"
#include "oot3d_top_screen_config.h"
#include "oot3d_top_screen_mod_profile.h"

#include <span>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace Oot3dNativeGame {

class DevFreeCamera;
class NativeA32Memory;
class NativeA32Process;

bool ReadPlaySnapshot(NativeA32Memory &memory, Play::Snapshot *snapshot);
// Puts an item on the console's I button (ZR), on the save's item page as
// well: every new area fills the buttons from that page.
bool HoldPlayItem(NativeA32Memory &memory, const Play::HoldItem &hold);

// The game's own names and descriptions, in the language it runs in, from
// its message file (rom:/message/eu/eu.qm).
class PlayTexts {
public:
  void Load(std::vector<std::uint8_t> file, std::uint8_t systemLanguage);
  [[nodiscard]] Play::ItemText Item(std::uint8_t item) const;
  [[nodiscard]] std::string Song(std::uint8_t song) const;
  // What Link may answer to a message, in its order; none for most.
  [[nodiscard]] const std::vector<std::string> &Answers(std::uint16_t message) const;

private:
  struct Place {
    std::uint32_t Offset = 0U, Size = 0U;
  };
  [[nodiscard]] Play::ItemText Read(std::uint32_t message) const;
  std::vector<std::uint8_t> mFile;
  std::unordered_map<std::uint32_t, Place> mMessages;
  mutable std::unordered_map<std::uint16_t, std::vector<std::string>> mAnswers;
};

class PlayUiRuntime {
public:
  struct Outcome {
    Play::Command Run = Play::Command::None;
    std::optional<std::uint8_t> ShowSong;
  };

  // The button that does what the HUD's word says, if any does.
  enum class WordKey : std::uint8_t { None, A, B, Y };

  PlayTexts Texts;
  // The question the game waits with, if any; the session keeps it.
  std::optional<MessageChoice> Question;

  // Before the guest's refresh. `startPressed` is START in play, taken from
  // the native route when it opens the pause menu here.
  bool HasState = false; // a save state to load; the session keeps it
  bool Update(NativeA32Process &process, const TopScreenUiConfig &config, NativeA32InputFrame &frame, bool &startPressed,
              DevFreeCamera &camera, std::uint32_t returnAddress, Outcome *outcome, std::string *error);

  [[nodiscard]] Play::Screen Screen() const noexcept { return mUi.Current(); }
  // The one still or already seen, and its movement, once per presented frame.
  [[nodiscard]] Play::Screen DrawnScreen() const noexcept { return mUi.Drawn(); }
  [[nodiscard]] std::optional<std::uint8_t> DescribedItem() const { return mUi.DescribedItem(mState); }
  void Advance(float seconds) { mUi.Advance(seconds, mState); }
  // The camera around Link is this menu's, not the photo mode's.
  [[nodiscard]] bool OwnsCamera() const noexcept { return mOwnsCamera; }
  [[nodiscard]] bool PlayingOcarina() const noexcept { return mPlayingOcarina; }
  [[nodiscard]] WordKey KeyOfWord() const noexcept { return mWordKey; }
  [[nodiscard]] const Play::Snapshot &State() const noexcept { return mState; }
  void Append(std::vector<oot3d::ui::UiPrimitive> &output, const Play::Look &look, float width, float height) const {
    mUi.Append(output, mState, look, width, height);
  }

private:
  Play::PlayUi mUi;
  Play::Snapshot mState;
  std::uint32_t mReleaseButtons = 0U; // held since a screen closed
  bool mReleaseZl = false, mReleaseZr = false;
  std::uint32_t mPreviousButtons = 0U;
  bool mPreviousZl = false;
  std::uint32_t mMoveAsked = 0U; // refreshes a jump or a roll may still wait for
  bool mAskedRoll = false;
  bool mSprint = false; // B is still held from the roll
  WordKey mWordKey = WordKey::A;
  bool mDoes = false; // B is held for what the word said
  std::uint32_t mMoveButtons = 0U; // pressed for a move: not the game's until let go of
  std::uint32_t mInPlay = 0U;    // refreshes since the player got the controls back
  std::uint32_t mTargetHeld = 0U;
  std::uint32_t mStrike = 0U;     // refreshes until a swing from behind the shield is over
  std::uint32_t mShieldDown = 0U; // refreshes it stays down for a swing or an item
  std::uint32_t mChangeHeld = 0U; // refreshes the change button has been held
  std::uint32_t mArrow = 0U;     // the direction that changes gear, while held
  std::uint32_t mArrowHeld = 0U; // refreshes
  std::uint32_t mArrowTap = 0U;  // the short press the game still gets
  std::uint32_t mArrowTapLeft = 0U;
  std::uint8_t mElementBow = 0U; // the chosen bow with an element
  bool mOwnsCamera = false;
  float mTurn = 0.0F; // degrees around Link
  bool mPlayingOcarina = false;
  bool mMusicLow = false;
  std::uint32_t mQuestionAge = 0U; // refreshes it has been waiting
  std::uint32_t mAnswer = 0U;      // refreshes A is still held to give the last answer
  std::uint32_t mPageFollows = 0U; // refreshes the menu's map or save page may take to open
};

// The word of A in the composed HUD, while there is one.
[[nodiscard]] bool ShowsActionWord(std::span<const oot3d::ui::UiPrimitive> hud);
// The HUD of the modern controls: one dark slot at the top right with the item
// the button holds, the button that changes it above and the one that uses it
// below. The rings go; A keeps its key and its word while it has something to
// do, and B stays while it holds something else than a sword.
void ApplyModernHud(std::vector<oot3d::ui::UiPrimitive> &hud, const TopScreenUiConfig &config, const Play::Snapshot &state,
                    bool actionShown,                     const Play::Look &look);
// While the pause menu is open: hearts, magic and rupees only.
void KeepPauseHud(std::vector<oot3d::ui::UiPrimitive> &hud, const Play::Snapshot &state);

} // namespace Oot3dNativeGame
