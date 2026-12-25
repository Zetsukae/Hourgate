#pragma once

#include "oot3d_play_cinematic.h"

namespace Oot3dNativeGame {

class NativeA32Memory;

// What the game directs now.
[[nodiscard]] Play::Cinematic ReadCinematic(NativeA32Memory &memory);

} // namespace Oot3dNativeGame
