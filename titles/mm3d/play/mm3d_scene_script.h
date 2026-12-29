#pragma once

// The script of a scene as the game has it in memory: its commands, each with
// entries that begin and end at a frame of the scene. While a skipped scene is
// hidden, the frames on which none begins or ends can be left out.

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace Oot3dNativeGame::Mm3dPlay {

inline constexpr std::uint32_t kSceneScriptMagic = 0x4A444200U; // "\0BDJ"
// What an entry sets going gets this many frames of its own.
inline constexpr std::uint32_t kSceneSettles = 6U;

// The size of a command's entries; 0 for a command that is not known.
[[nodiscard]] constexpr std::uint32_t SceneEntryBytes(std::uint32_t command) noexcept {
  if (command == 10U) return 12U;                                       // texts
  if (command >= 100U && command < 150U) return 48U;                    // what an actor does
  if (command == 150U || command == 151U) return 8U;                    // effects, light
  if (command >= 152U && command <= 157U) return 12U;                   // fades, the clock
  if (command >= 200U && command < 300U) return 48U;                    // Link, actors
  if (command >= 300U && command <= 307U) return 8U;                    // music
  if (command == 350U || command == 351U) return 8U;                    // where it leads
  if (command == 400U) return 12U;                                      // rumble
  if (command >= 500U && command < 600U) return 48U;                    // actors
  return 0U;
}

// Every frame on which something begins or ends, in order. Nothing when a part
// of the script is not understood: then no frame may be left out. `word` reads
// four bytes at an address: std::optional<std::uint32_t>(std::uint32_t).
template <typename ReadWord>
[[nodiscard]] std::optional<std::vector<std::uint16_t>> ReadSceneStops(std::uint32_t script, ReadWord &&word) {
  constexpr std::uint32_t kHeader = 0x30U, kCamera = 90U, kMostCommands = 256U, kMostEntries = 1024U, kMostCameraBytes = 0x40000U;
  const auto magic = word(script), commands = word(script + kHeader), frames = word(script + kHeader + 4U);
  if (!magic || !commands || !frames || *magic != kSceneScriptMagic || *commands > kMostCommands || *frames == 0U || *frames > 0xFFF0U)
    return std::nullopt;
  std::vector<std::uint16_t> stops{0U, static_cast<std::uint16_t>(*frames)};
  auto at = script + kHeader + 8U;
  for (std::uint32_t index = 0; index < *commands; ++index) {
    const auto command = word(at), count = word(at + 4U);
    if (!command || !count) return std::nullopt;
    at += 8U;
    if (*command == kCamera) {
      if (*count > kMostCameraBytes) return std::nullopt;
      at += *count;
      continue;
    }
    const auto bytes = SceneEntryBytes(*command);
    if (bytes == 0U || *count > kMostEntries) return std::nullopt;
    for (std::uint32_t entry = 0; entry < *count; ++entry, at += bytes) {
      const auto first = word(at), second = word(at + 4U);
      if (!first || !second) return std::nullopt;
      const auto begins = *first >> 16U, ends = *second & 0xFFFFU;
      if (begins > ends) return std::nullopt;
      stops.push_back(static_cast<std::uint16_t>(begins));
      stops.push_back(static_cast<std::uint16_t>(ends));
    }
  }
  std::sort(stops.begin(), stops.end());
  stops.erase(std::unique(stops.begin(), stops.end()), stops.end());
  return stops;
}

// The frame a hidden scene may go on from: the same one, or two before the
// next stop, so that the frame before it and the stop itself are played.
[[nodiscard]] inline std::uint16_t SceneGoesOnFrom(const std::vector<std::uint16_t> &stops, std::uint16_t frame,
                                                   std::uint32_t settles = kSceneSettles) noexcept {
  const auto next = std::find_if(stops.begin(), stops.end(), [&](std::uint16_t stop) { return stop + settles > frame; });
  if (next == stops.end() || *next < 2U) return frame;
  return std::max<std::uint16_t>(frame, static_cast<std::uint16_t>(*next - 2U));
}

} // namespace Oot3dNativeGame::Mm3dPlay
