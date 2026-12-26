#include "mm3d_play_texts.h"

#include <array>
#include <cstring>
#include <utility>

namespace Oot3dNativeGame::Mm3dPlay {

std::string MessageFile(std::uint8_t systemLanguage) {
  constexpr std::array<char, 6> kLetter{'e', 'e', 'f', 'g', 'i', 's'};
  return std::string("eu") + (systemLanguage < kLetter.size() ? kLetter[systemLanguage] : 'e') + ".gmsg";
}

void Texts::Load(std::vector<std::uint8_t> file) {
  mFile = std::move(file);
  mMessages.clear();
  const auto word = [&](std::size_t at) {
    std::uint32_t value = 0U;
    if (at + 4U <= mFile.size()) std::memcpy(&value, mFile.data() + at, 4U);
    return value;
  };
  if (mFile.size() < 16U || std::memcmp(mFile.data(), "GMSG", 4U) != 0) return;
  const std::size_t count = word(8U);
  constexpr std::size_t kEntry = 20U;
  for (std::size_t index = 0; index < count && 16U + (index + 1U) * kEntry <= mFile.size(); ++index) {
    const std::size_t entry = 16U + index * kEntry;
    const Place place{word(entry + 12U), word(entry + 16U)};
    if (place.Size != 0U && place.Offset <= mFile.size() && place.Size <= mFile.size() - place.Offset)
      mMessages[static_cast<std::uint16_t>(word(entry))] = place;
  }
}

namespace {
// The messages of the gear and the keepsakes are not in the order of the items.
std::uint16_t MessageOf(std::uint8_t item) {
  struct Run {
    std::uint8_t First, Last;
    std::uint16_t Message;
  };
  constexpr std::array<Run, 10> kRuns{{{0x4D, 0x4F, 0x1784}, {0x51, 0x52, 0x1788}, {0x53, 0x55, 0x178A}, {0x56, 0x58, 0x178D}, {0x59, 0x5B, 0x1793},
                                       {0x5D, 0x60, 0x1798}, {0x6D, 0x6D, 0x1796}, {0x6E, 0x6E, 0x17B2}, {0x70, 0x70, 0x17AA}, {0x77, 0x77, 0x17B1}}};
  for (const auto &run : kRuns)
    if (item >= run.First && item <= run.Last) return static_cast<std::uint16_t>(run.Message + item - run.First);
  return static_cast<std::uint16_t>(0x1700U + item);
}
} // namespace

Play::ItemText Texts::Item(std::uint8_t item, const ButtonNames &button) const { return Message(MessageOf(item), button); }

Play::ItemText Texts::Message(std::uint16_t message, const ButtonNames &button) const {
  Play::ItemText text;
  const auto found = mMessages.find(message);
  if (found == mMessages.end()) return text;
  const auto *bytes = mFile.data() + found->second.Offset;
  const std::size_t size = found->second.Size;
  bool name = true;
  std::string last;
  std::size_t buttonsEnd = std::string::npos; // where the last named button stands in the description
  for (std::size_t at = 0; at < size && bytes[at] != 0U;) {
    if (bytes[at] != 0x7FU) {
      (name ? text.Name : text.Description) += static_cast<char>(bytes[at++]);
      continue;
    }
    // The mark, a pad to an even place, and words of two bytes.
    at = (at + 2U) & ~std::size_t{1U};
    if (at + 2U > size) break;
    const unsigned code = bytes[at] | bytes[at + 1U] << 8U;
    at += 2U;
    if (code == 0U) break;
    if (code == 0x01U) {
      if (!name && !text.Description.empty() && text.Description.back() != ' ') text.Description += ' ';
      name = false;
    } else if (code == 0x3AU) {
      at += 2U;
    } else if (code == 0x25U && at + 2U <= size) {
      const unsigned key = bytes[at] | bytes[at + 1U] << 8U;
      at += 2U;
      if (name) continue;
      // "X, Y, I or II" becomes the one button there is now.
      const auto said = button(key);
      if (buttonsEnd != std::string::npos && said == last && text.Description.size() - buttonsEnd <= 6U) {
        text.Description.resize(buttonsEnd);
        continue;
      }
      text.Description += said;
      last = said, buttonsEnd = text.Description.size();
    }
  }
  return text;
}

std::string Texts::Song(std::uint8_t song) const {
  constexpr std::array<std::uint16_t, Play::kSongCount> kMessages{0x4E39, 0x4E3A, 0x4E3D, 0x4E40, 0x4E44, 0x4E3B,
                                                                  0x4E3E, 0x4E41, 0x4E45, 0x4E3C, 0x4E3F, 0x4E42};
  return song < kMessages.size() ? Message(kMessages[song], [](unsigned) { return std::string(); }).Name : std::string{};
}

} // namespace Oot3dNativeGame::Mm3dPlay
