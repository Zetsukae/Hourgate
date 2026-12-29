#pragma once

// Skipping a cinematic: the first press says so at the lower right, the second
// skips it. The game plays the rest of the scene itself, many times as fast
// and out of sight, so whatever it gives, changes or remembers in the scene
// happens as ever.

#include "oot3d_ui/ui_primitives.h"

#include <cstdint>
#include <string>
#include <vector>

namespace Oot3dNativeGame::Play {

struct Cinematic {
  bool Running = false; // a scene of the game's own direction
  bool InPlay = false;  // the player moves Link
  bool Asks = false;    // the game waits for an answer or a tune
  bool Talks = false;   // a text is up
  bool Yields = false;  // the game itself may cut it short for a press of A
  std::uint32_t Moment = 0U; // changes as the scene goes on
  bool Title = false;   // the title's demonstration: its own keys work there
};

// Drawing also tells the game which actors are near enough to act, so a hidden
// scene is still drawn now and then: true for the drawings to leave out.
[[nodiscard]] bool LeavesOutHiddenDrawing(std::uint32_t &drawings) noexcept;

class CinematicSkip {
public:
  enum class Key : std::uint8_t { None, Menu, PutAway };
  struct Step {
    bool TakesKeys = false; // Menu and PutAway are not the game's now
    bool TurnsText = false; // press A for the game
  };

  // Before each refresh of the game, with the key pressed anew.
  Step Refresh(const Cinematic &scene, Key pressed);
  // Once per presented frame.
  void Advance(float seconds);
  // Nothing of the game can be seen: it may run ahead, in silence.
  [[nodiscard]] bool Hidden() const noexcept { return mSkipping && mDark >= 1.0F; }
  [[nodiscard]] bool Skipping() const noexcept { return mSkipping; }
  [[nodiscard]] bool Drawn() const noexcept { return mDark > 0.0F || mNotice > 0.0F; }
  [[nodiscard]] Key Asked() const noexcept { return mKey; }
  // `prompt` is the picture of the key to press again.
  void Append(std::vector<oot3d::ui::UiPrimitive> &output, const std::string &prompt, float width, float height) const;

private:
  void Stop() noexcept;
  Key mKey = Key::None;
  bool mAsking = false, mSkipping = false;
  bool mSaysSkipping = false;         // what the notice says, also while it goes
  float mSkippedFor = 0.0F;           // seconds
  float mAskedFor = 0.0F;             // seconds the notice has stood
  float mNotice = 0.0F, mDark = 0.0F; // 0 to 1
  std::uint32_t mRefreshes = 0U, mInPlay = 0U, mStill = 0U, mText = 0U, mMoment = 0U, mStands = 0U;
  std::uint32_t mAfter = 0U; // refreshes in which a late press does nothing
};

} // namespace Oot3dNativeGame::Play
