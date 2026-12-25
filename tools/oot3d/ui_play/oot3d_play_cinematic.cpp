#include "oot3d_play_cinematic.h"

#include "oot3d_menu_draw.h"
#include "oot3d_menu_motion.h"

#include <algorithm>

namespace Oot3dNativeGame::Play {

void CinematicSkip::Stop() noexcept {
  mAsking = mSkipping = false;
  mRefreshes = mInPlay = mStill = mText = mStands = 0U;
}

CinematicSkip::Step CinematicSkip::Refresh(const Cinematic &scene, Key pressed) {
  // One scene may lead to another through a change of place; then neither
  // runs for a while. Longer than that, something waits for the player.
  constexpr std::uint32_t kBackInPlay = 8U, kBetweenScenes = 900U;
  // And a text that stays through all presses wants something else.
  constexpr std::uint32_t kTextStands = 600U;
  // The longest one, the ending, takes about a quarter of an hour.
  constexpr std::uint32_t kLongest = 20U * 60U * 60U;
  if (mSkipping) {
    ++mRefreshes;
    mInPlay = !scene.Running && scene.InPlay ? mInPlay + 1U : 0U;
    mStill = scene.Running ? 0U : mStill + 1U;
    mStands = scene.Talks && scene.Moment == mMoment ? mStands + 1U : 0U;
    mMoment = scene.Moment;
    if (scene.Asks || mStands >= kTextStands || scene.Title || mInPlay >= kBackInPlay || mStill >= kBetweenScenes || mRefreshes >= kLongest || pressed != Key::None) {
      Stop();
      return {.TakesKeys = pressed != Key::None};
    }
    mText = scene.Running && scene.Talks ? mText + 1U : 0U;
    // Pressed anew every few refreshes: one press turns one text.
    return {.TakesKeys = true, .TurnsText = mText % 8U >= 4U};
  }
  if (!scene.Running || scene.Title || scene.Asks) {
    mAsking = false;
    return {};
  }
  if (pressed != Key::None) {
    if (mAsking) {
      Stop();
      mSkipping = true;
    } else {
      mAsking = true;
      mAskedFor = 0.0F;
      mKey = pressed;
    }
  }
  return {.TakesKeys = true};
}

void CinematicSkip::Advance(float seconds) {
  constexpr float kStands = 4.0F, kComes = 0.18F, kDarkens = 0.25F, kClears = 0.40F;
  if (mAsking && (mAskedFor += seconds) >= kStands) mAsking = false;
  const float step = Menu::MotionStep(seconds);
  mNotice = std::clamp(mNotice + (mAsking ? step / kComes : -step / kComes), 0.0F, 1.0F);
  mDark = std::clamp(mDark + (mSkipping ? step / kDarkens : -step / kClears), 0.0F, 1.0F);
}

void CinematicSkip::Append(std::vector<oot3d::ui::UiPrimitive> &output, const std::string &prompt, float width, float height) const {
  using namespace Menu;
  using namespace Menu::Draw;
  if (mDark > 0.0F) Quad(output, {0.0F, 0.0F, width, height}, {0.0F, 0.0F, 0.0F, mDark}, 0U);
  if (mNotice <= 0.0F) return;
  const float dp = height / 1080.0F, size = 34.0F * dp, tall = 78.0F * dp, side = 34.0F * dp;
  const Palette palette;
  const std::string before = "Press ", after = " again to skip";
  const float first = MeasureText(FontStyle::Heading, size, before), key = MeasureText(FontStyle::Heading, size, prompt),
              last = MeasureText(FontStyle::Heading, size, after);
  const float wide = first + key + last + 2.0F * side;
  const UiRect box{width - 56.0F * dp - wide, height - 52.0F * dp - tall, wide, tall};
  const auto from = output.size();
  Slot(output, box, dp, palette, 0.86F, 1U);
  float x = box.x + side;
  const float line = CenteredBaseline(size, box.y, tall);
  for (const auto *text : {&before, &prompt, &after})
    x += AppendText(output, Lettering(size, palette.Text, palette, TextAlign::Left, 2U), x, line, *text);
  const float come = Settle(mNotice);
  MoveDrawing(output, from, {.Alpha = come, .X = (1.0F - come) * 36.0F * dp});
}

} // namespace Oot3dNativeGame::Play
