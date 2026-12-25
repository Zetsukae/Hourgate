#include "oot3d_play_answers.h"

#include "oot3d_menu_draw.h"
#include "oot3d_menu_motion.h"

#include <algorithm>
#include <cmath>

namespace Oot3dNativeGame::Play {
namespace {

using namespace Menu;
using namespace Menu::Draw;

constexpr float kUnit = 240.0F / 1080.0F; // a dp
constexpr float kLetters = 47.0F, kTall = 84.0F, kGap = 14.0F, kSide = 44.0F, kLeast = 270.0F, kMostText = 600.0F;
constexpr float kCap = 60.0F, kBody = 104.0F; // texels of a round end and of the button's height

float TextWidth(const std::vector<std::string> &answers) {
  float width = 0.0F;
  for (const auto &answer : answers) width = std::max(width, MeasureText(FontStyle::Heading, kLetters, answer));
  return width;
}

} // namespace

float AnswerWidth(const std::vector<std::string> &answers) {
  if (answers.empty()) return 0.0F;
  return std::max(kLeast, std::min(TextWidth(answers), kMostText) + 2.0F * kSide) * kUnit;
}

void AnswerButtons::Advance(float seconds, std::uint16_t message, std::size_t selected) {
  const auto at = static_cast<float>(selected);
  if (!mShown || message != mMessage) mTime = 0.0F, mAt = at;
  mShown = true;
  mMessage = message;
  mTime += seconds;
  mAt = GlideTo(mAt, at, seconds, 0.045F);
}

void AnswerButtons::Append(std::vector<oot3d::ui::UiPrimitive> &output, const std::vector<std::string> &answers, float left, float middle,
                           const std::string &last) const {
  if (!mShown || answers.empty()) return;
  const Palette palette;
  const float width = AnswerWidth(answers), height = kTall * kUnit, step = (kTall + kGap) * kUnit, texel = height / kBody;
  const float letters = kLetters * std::min(1.0F, kMostText / std::max(TextWidth(answers), 1.0F)) * kUnit;
  const float top = middle - (step * static_cast<float>(answers.size()) - kGap * kUnit) * 0.5F;
  const auto grown = [&](const MenuArtCell &cell, float y) {
    const float out = (cell.Height - kBody) * 0.5F * texel;
    return UiRect{left - out, y - out, width + 2.0F * out, height + 2.0F * out};
  };
  const auto draw = [&](const MenuArtCell &cell, float cap, float y, std::uint32_t layer) {
    Stretch([&](const MenuArtCell &piece, const UiRect &at) { Part(output, piece, at, layer); }, cell, cap, grown(cell, y), texel);
  };
  // One after the other, from the right.
  const auto arrived = [&](float index) { return Settle((mTime - index * 0.05F) / 0.2F); };
  for (std::size_t index = 0; index < answers.size(); ++index) {
    const auto from = output.size();
    const auto place = static_cast<float>(index);
    const float y = top + step * place, chosen = std::clamp(1.0F - std::abs(mAt - place), 0.0F, 1.0F);
    draw(kPartAnswer, kCap, y, 0U);
    UiColor color = palette.Text;
    color.alpha = 0.72F + 0.28F * chosen;
    AppendText(output, Lettering(letters, color, palette, TextAlign::Center, 1U), left + width * 0.5F, CenteredBaseline(letters, y, height), answers[index]);
    if (index + 1U == answers.size() && !last.empty())
      AppendText(output, Lettering(30.0F * kUnit, palette.Text, palette, TextAlign::Center, 3U), left + width - 16.0F * kUnit,
                 y + height + 6.0F * kUnit, last);
    const float t = arrived(place);
    MoveDrawing(output, from, {.Alpha = t, .X = (1.0F - t) * 12.0F});
  }
  const auto from = output.size();
  const float y = top + step * mAt;
  draw(kPartAnswerRing, kCap + kRingMargin, y, 2U);
  const float tall = 40.0F * kUnit, wide = tall * kPartChevrons.Width / kPartChevrons.Height;
  Part(output, kPartChevrons, {left - wide * 0.78F, y + (height - tall) * 0.5F, wide, tall}, 3U);
  const float t = arrived(mAt);
  MoveDrawing(output, from, {.Alpha = t, .X = (1.0F - t) * 12.0F});
}

} // namespace Oot3dNativeGame::Play
