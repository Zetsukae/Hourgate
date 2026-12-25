#pragma once

// The game's message window, smaller and with centred lines. An item's picture
// has the left end of a wider box to itself, and the answers to a question
// leave the box: the play screens show them as buttons beside it. The window's
// pieces (the box, the arrow, the letters) are moved for one draw only: their
// matrices are put back after it. The letters' corners stay where the centring
// put them, as the renderer reads them after the draw; the game's own corners
// are remembered, so that pictures within a line (buttons) move along with it.

#include "oot3d_native_a32_memory.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

namespace Oot3dNativeGame {

// The answers of the message on show, and where their buttons go: right of
// `Left`, round `Middle` (400 x 240, Y down).
struct MessageChoice {
  std::uint16_t Message = 0U;
  std::uint32_t Selected = 0U;
  float Left = 0.0F, Middle = 0.0F;
};

class MessageLayout {
public:
  // How wide the buttons of a message's answers are; 0 without answers.
  std::function<float(std::uint16_t message)> AnswerWidth;
  // While the game waits for an answer.
  [[nodiscard]] std::optional<MessageChoice> Choice(NativeA32Memory &memory) const;
  // Points at an answer, as the stick would.
  static bool Select(NativeA32Memory &memory, std::uint32_t answer);

  // `window` is r0 of MessageWindow_Draw (0x004421B8).
  void Begin(NativeA32Memory &memory, std::uint32_t window);
  void End(NativeA32Memory &memory);
  [[nodiscard]] bool Pending() const noexcept { return !mSaved.empty(); }

private:
  struct Saved {
    std::uint32_t Address = 0U;
    std::array<float, 12> Matrix{};
  };
  std::vector<Saved> mSaved;
  // The letters as the game set them, and as they stand centred.
  std::vector<std::uint8_t> mGiven, mCentred;
  std::uint32_t mWindow = 0U;
  std::uint16_t mMessage = 0U;
  float mAside = 0.0F; // how far the box has moved left for the answers
  float mLower = 0.0F; // how far the question has moved into their place
  float mRight = 0.0F, mMiddle = 0.0F; // the box as last drawn
};

} // namespace Oot3dNativeGame
