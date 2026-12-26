#pragma once

// Majora's Mask 3D's archives: LzS packing round a GAR, for the pictures and
// models the interface takes from the player's own game.

#include <array>
#include <cstdint>
#include <cstring>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace Oot3dNativeGame::Mm3dPlay {

inline std::uint32_t Little32(std::span<const std::uint8_t> bytes, std::size_t at) {
  if (at > bytes.size() || bytes.size() - at < 4U) throw std::runtime_error("the archive is cut short");
  std::uint32_t value = 0U;
  std::memcpy(&value, bytes.data() + at, 4U);
  return value;
}

// What `file` holds once unpacked; the file itself when it is not packed.
inline std::vector<std::uint8_t> Unpacked(std::vector<std::uint8_t> file) {
  if (file.size() < 16U || std::memcmp(file.data(), "LzS\x01", 4U) != 0) return file;
  const auto size = Little32(file, 8U);
  if (size > 64U * 1024U * 1024U) throw std::runtime_error("the archive asks for too much memory");
  std::vector<std::uint8_t> out;
  out.reserve(size);
  std::array<std::uint8_t, 4096> window{};
  std::size_t write = 0xFEEU, at = 16U;
  const auto put = [&](std::uint8_t value) {
    out.push_back(value);
    window[write] = value;
    write = (write + 1U) & 0xFFFU;
  };
  while (at < file.size() && out.size() < size) {
    const auto flags = file[at++];
    for (unsigned bit = 0; bit < 8U && at < file.size() && out.size() < size; ++bit) {
      if ((flags >> bit & 1U) != 0U) {
        put(file[at++]);
        continue;
      }
      if (at + 1U >= file.size()) throw std::runtime_error("the archive is cut short");
      const std::size_t from = file[at] | (file[at + 1U] & 0xF0U) << 4U;
      const unsigned count = (file[at + 1U] & 0x0FU) + 3U;
      at += 2U;
      for (unsigned index = 0; index < count && out.size() < size; ++index) put(window[(from + index) & 0xFFFU]);
    }
  }
  return out;
}

// One file of an unpacked archive by its name with its ending; empty if none.
inline std::span<const std::uint8_t> FileOfArchive(std::span<const std::uint8_t> archive, std::string_view wanted) {
  if (archive.size() < 0x20U || std::memcmp(archive.data(), "GAR\x02", 4U) != 0) return {};
  const auto count = Little32(archive, 8U) >> 16U;
  const auto names = Little32(archive, 0x10U), places = Little32(archive, 0x14U);
  for (std::size_t index = 0; index < count; ++index) {
    const auto at = Little32(archive, names + index * 12U + 8U);
    if (at >= archive.size()) continue;
    const auto *text = reinterpret_cast<const char *>(archive.data() + at);
    std::string_view name(text, strnlen(text, archive.size() - at));
    if (const auto folder = name.find_last_of("/\\"); folder != std::string_view::npos) name.remove_prefix(folder + 1U);
    if (name != wanted) continue;
    const auto from = Little32(archive, places + index * 4U), size = Little32(archive, names + index * 12U);
    if (from > archive.size() || size > archive.size() - from) throw std::runtime_error("the archive is cut short");
    return archive.subspan(from, size);
  }
  return {};
}

// Every file of an unpacked archive: its name with its ending, and its bytes.
template <class Each> void ForEachFile(std::span<const std::uint8_t> archive, const Each &each) {
  if (archive.size() < 0x20U || std::memcmp(archive.data(), "GAR\x02", 4U) != 0) return;
  const auto count = Little32(archive, 8U) >> 16U;
  const auto names = Little32(archive, 0x10U), places = Little32(archive, 0x14U);
  for (std::size_t index = 0; index < count; ++index) {
    const auto at = Little32(archive, names + index * 12U + 8U);
    if (at >= archive.size()) continue;
    const auto *text = reinterpret_cast<const char *>(archive.data() + at);
    std::string_view name(text, strnlen(text, archive.size() - at));
    if (const auto folder = name.find_last_of("/\\"); folder != std::string_view::npos) name.remove_prefix(folder + 1U);
    const auto from = Little32(archive, places + index * 4U), size = Little32(archive, names + index * 12U);
    if (from > archive.size() || size > archive.size() - from) throw std::runtime_error("the archive is cut short");
    each(name, archive.subspan(from, size));
  }
}

} // namespace Oot3dNativeGame::Mm3dPlay
