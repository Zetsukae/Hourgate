#include "oot3d_cinematic_state.h"

#include "oot3d_native_a32_memory.h"
#include "oot3d_top_screen_ocarina.h"

#include <cstdint>

namespace Oot3dNativeGame {
namespace {

constexpr std::uint32_t kSave = 0x00587958U, kGameMode = kSave + 0x14E4U;
constexpr std::uint32_t kPlayPointer = 0x005043E0U;
constexpr std::uint32_t kPlayPlayer = 0x20ACU;
// The state of the play's cutscene context: 0 none, else a scene runs, by a
// script or by the actors themselves (a boss's entrance).
constexpr std::uint32_t kPlayCutsceneState = 0x22A0U;
constexpr std::uint32_t kPlayTransition = 0x5C2DU;
constexpr std::uint32_t kPlayerDirected = 0x12BCU;
constexpr std::uint32_t kTextState = 0x005C27B0U, kTextChoice = 7U;
constexpr std::uint32_t kMessage = 0x005C27B8U, kTextBox = 0x005C27C0U, kStaff = 3U;
constexpr std::uint32_t kPlayCutsceneFrame = 0x22B8U;

} // namespace

Play::Cinematic ReadCinematic(NativeA32Memory &memory) {
  Play::Cinematic scene;
  std::uint32_t mode = 0U, play = 0U, player = 0U, text = 0U;
  std::uint8_t type = 0U, state = 0U, directed = 0U, transition = 0U;
  scene.Title = !memory.Read32(kGameMode, &mode) || mode != 0U;
  if (scene.Title || !memory.Read32(kPlayPointer, &play) || play == 0U || !memory.IsMapped(play, kPlayTransition + 1U) ||
      !memory.Read8(play + 0x100U, &type) || type != 3U || !memory.Read8(play + kPlayCutsceneState, &state) ||
      !memory.Read32(play + kPlayPlayer, &player) || player == 0U || !memory.IsMapped(player, 0x1730U))
    return scene;
  scene.Running = state != 0U;
  scene.InPlay = !scene.Running && memory.Read8(player + kPlayerDirected, &directed) && directed == 0U &&
                 memory.Read8(play + kPlayTransition, &transition) && transition == 0U;
  scene.Talks = memory.Read32(kTextState, &text) && text != 0U;
  TopScreenOcarinaState ocarina;
  std::uint32_t box = 0U, message = 0U;
  std::uint16_t frame = 0U;
  (void)memory.Read32(kTextBox, &box), (void)memory.Read32(kMessage, &message), (void)memory.Read16(play + kPlayCutsceneFrame, &frame);
  scene.Moment = (message << 16U) ^ (text << 12U) ^ frame;
  scene.Asks = text == kTextChoice || (scene.Talks && box == kStaff) || (ReadTopScreenOcarinaState(memory, &ocarina) && ocarina.Active);
  return scene;
}

} // namespace Oot3dNativeGame
