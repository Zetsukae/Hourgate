#pragma once

#include <algorithm>
#include <optional>

namespace Oot3dNativeGame::Mm3dPlay {

struct Airborne {
  float Height = 0.0F;  // over the ground below
  float Rise = 0.0F;    // units a step
  float Gravity = 0.0F; // added to it each step, below zero
  float Fastest = 0.0F; // the fall's limit, below zero
};

// Steps until the feet are down again, at most `most`.
constexpr int StepsInAir(Airborne air, int most) {
  int steps = 0;
  for (; steps < most && air.Height > 0.0F; ++steps) {
    air.Rise = std::max(air.Rise + air.Gravity, air.Fastest);
    air.Height += air.Rise;
  }
  return steps;
}

// How fast a flip of `frames` has to run to be over before the landing.
// Nothing if there is not enough air for one that still looks right.
constexpr std::optional<float> FlipSpeed(const Airborne &air, float frames, float usual) {
  constexpr float kHurried = 1.6F;
  constexpr int kLongest = 60;
  const int steps = StepsInAir(air, kLongest);
  if (steps == 0) return std::nullopt;
  const float needed = frames / static_cast<float>(steps);
  if (needed > usual * kHurried) return std::nullopt;
  return std::max(needed, usual);
}

} // namespace Oot3dNativeGame::Mm3dPlay
