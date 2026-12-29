#include "mm3d_scene_script.h"

#include <cstdio>
#include <cstdlib>
#include <map>

namespace {
using namespace Oot3dNativeGame::Mm3dPlay;

void Check(bool good, const char *what) {
  if (good) return;
  std::fprintf(stderr, "failed: %s\n", what);
  std::exit(1);
}

struct Script {
  static constexpr std::uint32_t kAt = 0x1000U;
  std::vector<std::uint32_t> Words;
  Script(std::uint32_t commands, std::uint32_t frames) : Words(14U) {
    Words[0] = kSceneScriptMagic, Words[12] = commands, Words[13] = frames;
  }
  void Command(std::uint32_t command, std::vector<std::array<std::uint16_t, 2>> entries) {
    Words.push_back(command), Words.push_back(static_cast<std::uint32_t>(entries.size()));
    for (const auto &[begins, ends] : entries) {
      const auto first = Words.size();
      Words.resize(first + SceneEntryBytes(command) / 4U);
      Words[first] = std::uint32_t(begins) << 16U | 1U, Words[first + 1U] = 0xABCD0000U | ends;
    }
  }
  [[nodiscard]] std::optional<std::vector<std::uint16_t>> Stops() const {
    return ReadSceneStops(kAt, [this](std::uint32_t at) -> std::optional<std::uint32_t> {
      const auto index = (at - kAt) / 4U;
      return at < kAt || index >= Words.size() ? std::nullopt : std::optional(Words[index]);
    });
  }
};
} // namespace

int main() {
  Script script(4U, 900U);
  script.Words.insert(script.Words.end(), {90U, 12U, 7U, 7U, 7U}); // the camera's block counts bytes
  script.Command(200U, {{0U, 300U}, {300U, 640U}});
  script.Command(10U, {{40U, 60U}});
  script.Command(350U, {{800U, 900U}});
  const auto stops = script.Stops();
  Check(stops.has_value(), "a known script is read");
  Check(*stops == std::vector<std::uint16_t>{0U, 40U, 60U, 300U, 640U, 800U, 900U}, "each begin and end once, in order");

  Check(SceneGoesOnFrom(*stops, 3U) == 3U, "what has begun gets its frames");
  Check(SceneGoesOnFrom(*stops, 6U) == 38U, "then on to the next stop");
  Check(SceneGoesOnFrom(*stops, 39U) == 39U, "never back, never past a stop");
  Check(SceneGoesOnFrom(*stops, 66U) == 298U, "a long wait is left out");
  Check(SceneGoesOnFrom(*stops, 906U) == 906U, "nothing after the last stop");
  Check(SceneGoesOnFrom({}, 50U) == 50U, "a script that was not read leaves out nothing");
  for (std::uint16_t frame = 0U, last = 0U; frame < 900U; ++frame) { // as the game goes: on, then one further
    frame = SceneGoesOnFrom(*stops, frame);
    for (const auto stop : *stops) Check(!(stop > last && stop <= frame), "every stop is played");
    last = frame + 1U;
  }

  Script unknown(1U, 900U);
  unknown.Words.insert(unknown.Words.end(), {999U, 1U, 0U, 0U});
  Check(!unknown.Stops(), "an unknown command: every frame is played");
  Script cut(2U, 900U);
  cut.Command(150U, {{1U, 2U}});
  Check(!cut.Stops(), "a script that ends early is not trusted");
  Script other(0U, 900U);
  other.Words[0] = 0U;
  Check(!other.Stops(), "something else than a script");
}
