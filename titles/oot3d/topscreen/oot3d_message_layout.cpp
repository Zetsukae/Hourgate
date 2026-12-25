#include "oot3d_message_layout.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <optional>

namespace Oot3dNativeGame {
namespace {

// The window's 256 elements (0x002F1280 draws one).
constexpr std::uint32_t kActive = 0x04U, kElements = 0x524U, kElementCount = 256U;
constexpr std::uint32_t kPlate = 1U, kNextArrow = 2U, kChoiceArrow = 3U, kText = 255U;
constexpr std::uint32_t kRenderer = 0x64U, kShadowRenderer = 0x68U, kVisible = 0x6DU, kModel = 0x78U;
constexpr std::uint32_t kFirstStaffNote = 0x96U, kLastStaffNote = 0x9AU;
// A renderer's 3 x 4 matrix in canvas units (400 x 240, Y down), and the
// letters' mesh: four corners each, top left, bottom left, top right, bottom right.
constexpr std::uint32_t kMatrix = 0x0CU, kMesh = 0x04U;
constexpr std::uint32_t kCorners = 0x04U, kPlaces = 0x08U, kColors = 0x0CU, kCornerCount = 0x10U, kMaximumCorners = 4096U;
// The copies of the corners the GPU reads, one for each frame in flight
// (0x0036759C fills them).
constexpr std::uint32_t kCopyCount = 0x128U, kCopies = 0x1A0U, kMaximumCopies = 4U;

// The message on show and the answer pointed at.
constexpr std::uint32_t kMessageId = 0x005C27B8U, kSelected = 0x005C283CU;
constexpr std::uint32_t kTextState = 0x005C27B0U, kAsking = 7U;
// The item's picture, drawn after the elements: which one (-1 none), and the
// object that has its renderer. Its corners are where it stands on the canvas.
constexpr std::uint32_t kPictureItem = 0x934U, kPictureObject = 0x930U, kPictureRenderer = 0x08U;

constexpr float kScale = 0.80F;
constexpr float kPlateHalfHeight = 39.0F, kAnswersFrom = 98.0F;
// With an item's picture the box is this much wider; the picture stands this
// far left of its middle and the words are centred in the rest.
constexpr float kPictureWiden = 1.08F, kPictureReach = 105.0F, kPictureRoom = 13.0F;
// The buttons end before this, and the box comes this close to them.
constexpr float kAnswersEnd = 396.0F, kAnswersGap = 5.0F, kAnswersArrows = 12.0F;
// Letters that are not to be seen stand this far off the picture.
constexpr float kAway = 4096.0F;
constexpr float kLineHeight = 16.0F, kGlide = 0.3F;
// A letter's cell starts this far left of the letter.
constexpr float kBearing = 2.0F, kLastAdvance = 7.0F, kSpaceAdvance = 5.0F;

struct Line {
  float Y = 0.0F, Start = 0.0F, Shift = 0.0F, Half = 0.0F;
  bool Answer = false;
};

class Reader {
public:
  explicit Reader(NativeA32Memory &memory) : mMemory(memory) {}
  std::uint32_t Word(std::uint32_t address) {
    std::uint32_t value = 0U;
    if (!mMemory.Read32(address, &value)) mGood = false;
    return value;
  }
  float Number(std::uint32_t address) { return std::bit_cast<float>(Word(address)); }
  [[nodiscard]] bool Good() const { return mGood; }

private:
  NativeA32Memory &mMemory;
  bool mGood = true;
};

std::optional<std::array<float, 12>> ReadMatrix(Reader &reader, std::uint32_t renderer) {
  std::array<float, 12> matrix{};
  for (std::uint32_t i = 0; i < matrix.size(); ++i) matrix[i] = reader.Number(renderer + kMatrix + i * 4U);
  if (!reader.Good() || !std::all_of(matrix.begin(), matrix.end(), [](float value) { return std::isfinite(value); })) return std::nullopt;
  return matrix;
}

bool WriteMatrix(NativeA32Memory &memory, std::uint32_t renderer, const std::array<float, 12> &matrix) {
  bool good = true;
  for (std::uint32_t i = 0; i < matrix.size(); ++i)
    good = memory.Write32(renderer + kMatrix + i * 4U, std::bit_cast<std::uint32_t>(matrix[i])) && good;
  return good;
}

// Brings the GPU's copies of the corners in step with the mesh.
void UpdateCopies(NativeA32Memory &memory, std::uint32_t renderer) {
  Reader reader(memory);
  const auto mesh = renderer != 0U ? reader.Word(renderer + kMesh) : 0U;
  if (mesh == 0U) return;
  const auto corners = reader.Word(mesh + kCorners), count = reader.Word(mesh + kCornerCount), copies = reader.Word(mesh + kCopyCount);
  if (!reader.Good() || corners == 0U || count == 0U || count > kMaximumCorners || copies == 0U || copies > kMaximumCopies) return;
  std::vector<std::uint8_t> wanted(count * 12U), present(wanted.size());
  if (!memory.ReadBytes(corners, wanted)) return;
  for (std::uint32_t i = 0; i < copies; ++i) {
    const auto copy = reader.Word(mesh + kCopies + i * 4U);
    if (copy != 0U && memory.ReadBytes(copy, present) && present != wanted) (void)memory.WriteBytes(copy, wanted);
  }
}

// Centres every line on `middle` (in the mesh's own units). `given` and
// `centred` are the corners before and after it the last time: letters that
// still stand there are taken from where the game had set them. Answers, which
// the game writes in green, go off the picture.
std::vector<Line> CentreLines(NativeA32Memory &memory, std::uint32_t renderer, float middle, bool hideAnswers,
                              std::vector<std::uint8_t> &given, std::vector<std::uint8_t> &centred) {
  Reader reader(memory);
  const auto mesh = reader.Word(renderer + kMesh);
  const auto corners = mesh != 0U ? reader.Word(mesh + kCorners) : 0U, places = mesh != 0U ? reader.Word(mesh + kPlaces) : 0U;
  const auto count = mesh != 0U ? reader.Word(mesh + kCornerCount) : 0U;
  if (!reader.Good() || corners == 0U || places == 0U || count < 4U || count > kMaximumCorners || count % 4U != 0U) return {};
  std::vector<std::uint8_t> present(count * 12U);
  if (!memory.ReadBytes(corners, present)) return {};
  if (present != centred) {
    given = present;
    for (std::size_t at = 0; at < given.size(); at += 12U) {
      float x = 0.0F;
      std::memcpy(&x, given.data() + at, 4U);
      if (x < kAway * 0.5F) continue;
      x -= kAway;
      std::memcpy(given.data() + at, &x, 4U);
    }
  }
  if (!memory.WriteBytes(corners, given)) return {};
  const auto colors = hideAnswers ? reader.Word(mesh + kColors) : 0U;
  const auto green = [&](std::size_t letter) {
    if (colors == 0U) return false;
    const auto at = colors + static_cast<std::uint32_t>(letter) * 64U;
    return reader.Number(at) < 0.6F && reader.Number(at + 4U) > 0.8F && reader.Number(at + 8U) < 0.7F;
  };
  struct Letter {
    float X, Y, U, V;
  };
  std::vector<Letter> letters(count / 4U);
  for (std::uint32_t i = 0; i < letters.size(); ++i)
    letters[i] = {reader.Number(corners + i * 48U), reader.Number(corners + i * 48U + 4U), reader.Number(places + i * 32U),
                  reader.Number(places + i * 32U + 4U)};
  if (!reader.Good()) return {};
  for (const auto &letter : letters)
    if (!std::isfinite(letter.X) || !std::isfinite(letter.Y) || std::abs(letter.X) > 1000.0F) return {};
  std::vector<Line> lines;
  for (std::size_t begin = 0; begin < letters.size();) {
    std::size_t end = begin + 1U;
    while (end < letters.size() && letters[end].Y == letters[begin].Y && letters[end].X > letters[end - 1U].X) ++end;
    // Spaces the game sets in front of a line to centre it itself.
    std::size_t first = begin;
    while (first + 1U < end && letters[first].U == letters[begin].U && letters[first].V == letters[begin].V &&
           letters[first + 1U].X - letters[first].X == kSpaceAdvance)
      ++first;
    if (first == begin + 1U) first = begin; // one narrow letter, not a row of spaces
    const float left = letters[first].X + kBearing, right = letters[end - 1U].X + kBearing + kLastAdvance;
    const bool answer = green(first);
    const float shift = answer ? kAway : std::floor(middle - (left + right) * 0.5F + 0.5F);
    if (shift != 0.0F)
      for (auto letter = static_cast<std::uint32_t>(begin); letter < end; ++letter)
        for (std::uint32_t corner = 0; corner < 4U; ++corner) {
          const auto address = corners + letter * 48U + corner * 12U;
          if (!memory.Write32(address, std::bit_cast<std::uint32_t>(reader.Number(address) + shift))) return lines;
        }
    lines.push_back({letters[begin].Y + 8.0F, letters[first].X + shift, shift, (right - left) * 0.5F, answer});
    begin = end;
  }
  centred.resize(present.size());
  if (!memory.ReadBytes(corners, centred)) centred.clear();
  return lines;
}

// Puts the item's picture on (x, y); false when there is none. Nothing else
// writes its matrix, so it is not put back.
bool SeatPicture(NativeA32Memory &memory, std::uint32_t window, float x, float y) {
  Reader reader(memory);
  const auto item = reader.Word(window + kPictureItem), object = reader.Word(window + kPictureObject);
  if (!reader.Good() || item == 0xFFFFFFFFU || object == 0U) return false;
  const auto renderer = reader.Word(object + kPictureRenderer), mesh = renderer != 0U ? reader.Word(renderer + kMesh) : 0U;
  const auto corners = mesh != 0U ? reader.Word(mesh + kCorners) : 0U;
  if (!reader.Good() || corners == 0U) return false;
  float left = 1000.0F, right = -1000.0F, top = 1000.0F, bottom = -1000.0F;
  for (std::uint32_t corner = 0; corner < 4U; ++corner) {
    const float atX = reader.Number(corners + corner * 12U), atY = reader.Number(corners + corner * 12U + 4U);
    left = std::min(left, atX), right = std::max(right, atX), top = std::min(top, atY), bottom = std::max(bottom, atY);
  }
  if (!reader.Good() || !(right > left) || !(bottom > top)) return false;
  return WriteMatrix(memory, renderer, {kScale, 0, 0, x - (left + right) * 0.5F * kScale, 0, kScale, 0, y - (top + bottom) * 0.5F * kScale, 0, 0, 1, 0});
}

} // namespace

void MessageLayout::Begin(NativeA32Memory &memory, std::uint32_t window) {
  End(memory); // a draw that never came to its end
  Reader reader(memory);
  std::uint8_t active = 0U;
  if (!memory.Read8(window + kActive, &active) || active == 0U) return;
  struct Element {
    std::uint32_t Index, Renderer, Shadow, Model;
  };
  std::vector<Element> elements;
  for (std::uint32_t index = 0; index < kElementCount; ++index) {
    const auto element = reader.Word(window + kElements + index * 4U);
    std::uint8_t visible = 0U;
    if (element == 0U || !memory.Read8(element + kVisible, &visible) || visible == 0U) continue;
    elements.push_back({index, reader.Word(element + kRenderer), reader.Word(element + kShadowRenderer), reader.Word(element + kModel)});
  }
  if (!reader.Good()) return;
  const auto find = [&](std::uint32_t index) {
    return std::find_if(elements.begin(), elements.end(), [index](const Element &element) { return element.Index == index; });
  };
  const auto plate = find(kPlate);
  // The ocarina's staff keeps its place: its notes are labelled from here.
  if (plate == elements.end() || plate->Renderer == 0U ||
      std::any_of(elements.begin(), elements.end(), [](const Element &e) { return e.Model >= kFirstStaffNote && e.Model <= kLastStaffNote; }))
    return;
  const auto box = ReadMatrix(reader, plate->Renderer);
  if (!box) return;
  const float middle = (*box)[3], centre = (*box)[7];
  std::uint16_t message = 0U;
  (void)memory.Read16(kMessageId, &message);
  const float answers = AnswerWidth ? AnswerWidth(message) : 0.0F;
  if (window != mWindow || message != mMessage) mAside = mLower = 0.0F;
  mWindow = window;
  mMessage = message;

  std::vector<Line> lines;
  float textLeft = 0.0F, textTop = 0.0F;
  if (const auto text = find(kText); text != elements.end() && text->Renderer != 0U)
    if (const auto matrix = ReadMatrix(reader, text->Renderer)) {
      textLeft = (*matrix)[3];
      textTop = (*matrix)[7];
      lines = CentreLines(memory, text->Renderer, middle - textLeft, answers > 0.0F, mGiven, mCentred);
      if (!lines.empty()) {
        UpdateCopies(memory, text->Renderer);
        UpdateCopies(memory, text->Shadow);
      }
    }

  const auto hidden = std::count_if(lines.begin(), lines.end(), [](const Line &line) { return line.Answer; });
  const bool picture = SeatPicture(memory, window, middle - kPictureReach, centre);
  // Beside the box, but clear of the question and of the arrows before them.
  float from = kAnswersFrom;
  for (const auto &line : lines)
    if (!line.Answer) from = std::max(from, line.Half * kScale + kAnswersArrows);
  // The question moves down into the place of its answers, and the box aside
  // where there is no room for the buttons.
  const float aside = hidden != 0 ? std::max(0.0F, middle + from + kAnswersGap + answers - kAnswersEnd) : 0.0F;
  mAside += (aside - mAside) * kGlide;
  mLower += (static_cast<float>(hidden) * kLineHeight * 0.5F - mLower) * kGlide;
  mRight = middle - mAside + from;
  mMiddle = centre;

  const auto place = [&](const Element &element, std::uint32_t renderer) {
    if (renderer == 0U || std::any_of(mSaved.begin(), mSaved.end(), [&](const Saved &saved) { return saved.Address == renderer; })) return;
    const auto matrix = ReadMatrix(reader, renderer);
    if (!matrix) return;
    auto placed = *matrix;
    if (element.Index == kNextArrow) {
      placed[3] = middle; // on the middle of the lower edge
      placed[7] = centre + kPlateHalfHeight * kScale;
    } else {
      const bool piece = element.Index == kPlate || element.Index == kText;
      if (!piece && !lines.empty()) {
        // The arrow of a choice stands before its line, wherever that begins;
        // a button's picture goes along with the words around it.
        const auto line = std::min_element(lines.begin(), lines.end(), [&](const Line &a, const Line &b) {
          return std::abs(textTop + a.Y - placed[7]) < std::abs(textTop + b.Y - placed[7]);
        });
        placed[3] = element.Index == kChoiceArrow ? textLeft + line->Start - 8.0F : placed[3] + line->Shift;
      }
      const bool words = element.Index != kPlate;
      placed[3] = middle + (placed[3] - middle) * kScale + (words && picture ? kPictureRoom : 0.0F);
      placed[7] = centre + (placed[7] + (words ? mLower : 0.0F) - centre) * kScale;
    }
    placed[3] -= mAside;
    for (const std::size_t i : {0U, 1U, 4U, 5U}) placed[i] *= kScale;
    if (element.Index == kPlate) placed[0] *= picture ? kPictureWiden : 1.0F;
    mSaved.push_back({renderer, *matrix});
    if (!WriteMatrix(memory, renderer, placed)) End(memory);
  };
  for (const auto &element : elements) {
    place(element, element.Renderer);
    place(element, element.Shadow);
  }
}

std::optional<MessageChoice> MessageLayout::Choice(NativeA32Memory &memory) const {
  std::uint8_t active = 0U, visible = 0U;
  std::uint32_t arrow = 0U, state = 0U;
  MessageChoice choice;
  if (mWindow == 0U || !AnswerWidth || !memory.Read8(mWindow + kActive, &active) || active == 0U || !memory.Read32(kTextState, &state) ||
      state != kAsking || !memory.Read32(mWindow + kElements + kChoiceArrow * 4U, &arrow) || arrow == 0U || !memory.Read8(arrow + kVisible, &visible) ||
      visible == 0U || !memory.Read16(kMessageId, &choice.Message) || !memory.Read32(kSelected, &choice.Selected) ||
      choice.Message != mMessage || !(AnswerWidth(choice.Message) > 0.0F))
    return std::nullopt;
  choice.Left = mRight + kAnswersGap;
  choice.Middle = mMiddle;
  return choice;
}

bool MessageLayout::Select(NativeA32Memory &memory, std::uint32_t answer) { return memory.Write32(kSelected, answer); }

void MessageLayout::End(NativeA32Memory &memory) {
  for (const auto &saved : mSaved) (void)WriteMatrix(memory, saved.Address, saved.Matrix);
  mSaved.clear();
}

} // namespace Oot3dNativeGame
