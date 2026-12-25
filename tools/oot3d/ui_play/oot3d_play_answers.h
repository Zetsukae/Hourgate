#pragma once

// The answers to a question of the game: round buttons beside its message box,
// a white frame and arrows at the one the game points at.

#include "oot3d_ui/ui_primitives.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace Oot3dNativeGame::Play {

// How wide the buttons are, in a picture 240 high; 0 without answers.
[[nodiscard]] float AnswerWidth(const std::vector<std::string> &answers);

class AnswerButtons {
public:
  void Hide() noexcept { mShown = false; }
  // Once per presented frame while the game waits for an answer.
  void Advance(float seconds, std::uint16_t message, std::size_t selected);
  // From `left` on, round `middle`. `last` is the button that gives the last
  // answer; empty leaves it out.
  void Append(std::vector<oot3d::ui::UiPrimitive> &output, const std::vector<std::string> &answers, float left, float middle,
              const std::string &last) const;

private:
  bool mShown = false;
  std::uint16_t mMessage = 0U;
  float mTime = 0.0F;
  float mAt = 0.0F; // where the frame is, in buttons
};

} // namespace Oot3dNativeGame::Play
