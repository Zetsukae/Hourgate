#include "mm3d_sheets.h"

#include "mm3d_archive.h"
#include "oot3d_menu_font.h"
#include "oot3d/renderer/map_texture_redraw.h"
#include "oot3d/renderer/pica_texture_decode.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <future>
#include <iostream>
#include <map>
#include <mutex>
#include <memory>
#include <string>

namespace Oot3dNativeGame::Mm3dPlay {
namespace {

struct Known {
  std::uint32_t Width = 0U, Height = 0U;
  std::vector<std::uint8_t> Bytes;
  std::uint8_t Format = 0U;
  std::string Name;
};

// The dates of the files: a sheet of thin system letters in cells of 8 by 16.
// Theirs become the menus' own, with a black border.
void PaintDates(std::vector<std::uint8_t> &large, std::uint32_t width, std::uint32_t scale) {
  const std::uint32_t across = 8U * scale, down = 16U * scale, stride = width * scale;
  const float unit = float(scale);
  std::vector<std::uint8_t> ink(std::size_t(across) * down), cover(ink.size());
  for (const char letter : std::string_view("0123456789:/")) {
    std::fill(ink.begin(), ink.end(), std::uint8_t{0});
    std::fill(cover.begin(), cover.end(), std::uint8_t{0});
    if (!Menu::PaintLetter(Menu::FontStyle::Body, std::uint32_t(letter), 14.0F * unit, 4.0F * unit, 12.0F * unit, 1.0F * unit, 0U, across, down, ink,
                           cover))
      continue;
    const auto cell = std::uint32_t(letter) - 32U;
    const std::size_t left = cell % 16U * across, top = cell / 16U * down;
    for (std::size_t y = 0; y < down; ++y)
      for (std::size_t x = 0; x < across; ++x) {
        auto *out = &large[((top + y) * stride + left + x) * 4U];
        out[0] = out[1] = out[2] = ink[y * across + x];
        out[3] = cover[y * across + x];
      }
  }
}

// Sheets that a screen shows at once are made while the screen before it is
// still up. They wait here until they are drawn, and then belong to the renderer.
class Ahead {
public:
  explicit Ahead(std::shared_future<std::vector<Known>> known) : mKnown(std::move(known)) {}
  void Start(std::string_view name) {
    const auto &sheets = mKnown.get();
    const std::scoped_lock lock(mMutex);
    for (std::size_t index = 0; index < sheets.size(); ++index) {
      const auto &sheet = sheets[index];
      if (!sheet.Name.starts_with(name) || mStarted[index + 1U]) continue;
      mStarted[index + 1U] = true;
      mPictures[index + 1U] = std::async(std::launch::async, [&sheet] {
        std::vector<std::uint8_t> native;
        if (!Oot3d::Renderer::DecodePicaTextureRgba8(sheet.Format, sheet.Width, sheet.Height, sheet.Bytes, native, nullptr)) native.clear();
        const auto scale = Oot3d::Renderer::SheetScale(sheet.Width, sheet.Height);
        auto large = Oot3d::Renderer::EnlargeSharp(native, sheet.Width, sheet.Height, scale);
        if (!large.empty() && sheet.Name.starts_with("ascii_8x16")) PaintDates(large, sheet.Width, scale);
        return large;
      });
    }
  }
  std::vector<std::uint8_t> Take(std::uint32_t sheet) {
    std::future<std::vector<std::uint8_t>> picture;
    {
      const std::scoped_lock lock(mMutex);
      if (const auto found = mPictures.find(sheet); found != mPictures.end()) picture = std::move(found->second);
    }
    return picture.valid() ? picture.get() : std::vector<std::uint8_t>{};
  }

private:
  std::shared_future<std::vector<Known>> mKnown; // outlives the work below
  std::mutex mMutex;
  std::map<std::uint32_t, bool> mStarted;
  std::map<std::uint32_t, std::future<std::vector<std::uint8_t>>> mPictures;
};

void Add(std::vector<Known> &sheets, std::string_view name, std::span<const std::uint8_t> file) {
  // Pictures as large as they are drawn.
  for (const auto *left : {"ed_image", "v2_story", "the_end", "dummy", "logo_fx", "bottom_bg", "up_bg"})
    if (name.find(left) != name.npos) return;
  const auto sheet = ReadSheetFile(file);
  if (sheet.Pixels.empty()) return;
  sheets.push_back({sheet.Width, sheet.Height, {sheet.Pixels.begin(), sheet.Pixels.end()}, sheet.Format, std::string(name)});
}

std::uint8_t FormatOf(std::uint32_t name) {
  switch (name) {
  case 0x14016752U: return 0U;
  case 0x14016754U: return 1U;
  case 0x80346752U: return 2U;
  case 0x83636754U: return 3U;
  case 0x80336752U: return 4U;
  case 0x14016758U: return 5U;
  case 0x14016757U: return 7U;
  case 0x14016756U: return 8U;
  case 0x67606758U: return 9U;
  case 0x0000675AU: return 12U;
  case 0x0000675BU: return 13U;
  default: return 0xFFU;
  }
}

// One texture of a cmb model by its name; empty if it has none.
SheetFile ReadModelTexture(std::span<const std::uint8_t> model, std::string_view wanted) {
  if (std::memcmp(model.data(), "cmb ", 4U) != 0) return {};
  // The table of textures has its own mark; the pixels' place is in the header.
  const auto mark = std::search(model.begin(), model.end(), std::begin("tex "), std::end("tex ") - 1);
  const auto table = std::size_t(mark - model.begin());
  if (mark == model.end() || model.size() - table < 12U) return {};
  std::size_t pixels = 0U;
  for (std::size_t at = 0x20U; at + 24U <= 0x4CU; at += 4U)
    if (Little32(model, at) == table) pixels = Little32(model, at + 20U);
  const auto count = Little32(model, table + 8U);
  for (std::size_t index = 0; index < count && index < 64U; ++index) {
    const auto at = table + 12U + index * 36U;
    if (model.size() < 36U || at > model.size() - 36U) return {};
    const auto *text = reinterpret_cast<const char *>(model.data() + at + 20U);
    if (std::string_view(text, strnlen(text, 16U)) != wanted) continue;
    const auto extent = Little32(model, at + 8U), size = Little32(model, at), from = Little32(model, at + 16U);
    const auto place = pixels + from;
    if (pixels == 0U || place > model.size() || size > model.size() - place || FormatOf(Little32(model, at + 12U)) == 0xFFU) return {};
    return {extent & 0xFFFFU, extent >> 16U, FormatOf(Little32(model, at + 12U)), model.subspan(place, size)};
  }
  return {};
}

std::vector<Known> ReadSheets(const TitlePlayUi::FileReader &read, std::uint8_t systemLanguage) {
  std::vector<Known> sheets;
  constexpr std::array<const char *, 9> kLanguages{"Japanese", "English", "French", "German", "Italian", "Spanish", "", "", "Dutch"};
  const std::string language = systemLanguage < kLanguages.size() && kLanguages[systemLanguage][0] != '\0' ? kLanguages[systemLanguage] : "English";
  for (const auto *archive : {"Joker.Main", "Joker.Main.FileSelect", "Joker.Main.HintMovie", "Joker.Main.Play", "Joker.Main.Play.Countdown",
                              "Joker.Main.Play.HintMovie", "Joker.Main.Play.Ocarina", "Joker.Main.Play.Option", "Joker.Main.Play.Perfect",
                              "Joker.Main.Play.SubMenu", "Joker.Main.Startup"})
    for (const auto &folder : {std::string("layout"), "EU_" + language, "US_" + language}) {
      const auto file = Unpacked(read(folder, std::string(archive) + ".gar"));
      ForEachFile(file, [&](std::string_view name, std::span<const std::uint8_t> bytes) {
        if (name.ends_with(".ctxb")) Add(sheets, name, bytes);
      });
    }
  // The world's map is a model; its picture is one of the textures inside.
  const auto file = Unpacked(read("world_map", "world_map.gar.lzs"));
  const auto model = FileOfArchive(file, "world.cmb");
  const auto map = model.size() > 0x40U ? ReadModelTexture(model, "map00") : SheetFile{};
  if (!map.Pixels.empty()) sheets.push_back({map.Width, map.Height, {map.Pixels.begin(), map.Pixels.end()}, map.Format, "map00"});
  return sheets;
}

// The game writes a byte or two into some sheets once they are loaded.
bool Same(std::span<const std::uint8_t> file, std::span<const std::uint8_t> drawn) {
  constexpr std::size_t kChanged = 16U;
  if (drawn.size() < file.size()) return false;
  for (std::size_t index = 0, changed = 0; index < file.size(); ++index)
    if (file[index] != drawn[index] && ++changed > kChanged) return false;
  return true;
}

} // namespace

SheetFile ReadSheetFile(std::span<const std::uint8_t> file) {
  if (file.size() < 0x24U || std::memcmp(file.data(), "ctxb", 4U) != 0) return {};
  const std::size_t record = std::size_t(Little32(file, 16U)) + 12U;
  const std::size_t pixels = std::size_t(Little32(file, 20U)) + Little32(file, record + 16U);
  const auto extent = Little32(file, record + 8U);
  SheetFile sheet{extent & 0xFFFFU, extent >> 16U, 0U, {}};
  sheet.Format = FormatOf(Little32(file, record + 12U));
  if (sheet.Format == 0xFFU) return {};
  std::size_t size = Little32(file, record);
  // Smaller levels may follow the first.
  const auto levels = std::max<std::uint32_t>(Little32(file, record + 4U) & 0xFFFFU, 1U);
  if (levels > 1U) {
    std::size_t parts = 0U;
    for (std::uint32_t level = 0; level < levels && level < 12U; ++level) parts += std::size_t{1} << 2U * (levels - 1U - level);
    size = size * (std::size_t{1} << 2U * (levels - 1U)) / parts;
  }
  if (pixels > file.size() || size > file.size() - pixels || size == 0U) return {};
  sheet.Pixels = file.subspan(pixels, size);
  return sheet;
}

void PaintPlates(std::span<const std::uint8_t> native, std::span<std::uint8_t> painted, std::uint32_t scale) {
  constexpr std::uint32_t kSide = 256U, kPlate = 64U;
  const std::size_t width = std::size_t(kSide) * scale;
  if (native.size() != std::size_t(kSide) * kSide * 4U || painted.size() != width * width * 4U) return;
  for (std::size_t y = 0; y < width; ++y) {
    if (y / (kPlate * scale) == 1U) continue; // the sign stays wood
    for (std::size_t x = 0; x < width; ++x) {
      auto *out = &painted[(y * width + x) * 4U];
      const float light = float(out[0] + out[1] + out[2]) / 3.0F;
      constexpr std::array<float, 3> kViolet{1.12F, 0.76F, 1.80F};
      for (std::size_t c = 0; c < 3U; ++c) out[c] = std::uint8_t(std::lround(std::min(light * kViolet[c], 255.0F)));
    }
  }
  // The ocarina's lines: rows of red across the last plate.
  const auto red = [&](std::uint32_t x, std::uint32_t y) {
    const auto *pixel = &native[(std::size_t(y) * kSide + x) * 4U];
    return pixel[3] > 128U && pixel[0] > 150U;
  };
  for (std::uint32_t top = 3U * kPlate; top < kSide; ++top) {
    if (!red(kSide / 2U, top)) continue;
    std::uint32_t bottom = top, left = kSide / 2U, right = left;
    while (bottom < kSide && red(kSide / 2U, bottom)) ++bottom;
    while (left > 0U && red(left - 1U, top)) --left;
    while (right < kSide && red(right, top)) ++right;
    const float middle = float(top + bottom) * 0.5F * float(scale), half = 0.62F * float(scale);
    for (std::size_t y = std::size_t(top) * scale; y < std::size_t(bottom) * scale; ++y)
      for (std::size_t x = std::size_t(left) * scale; x < std::size_t(right) * scale; ++x) {
        const float cover = std::clamp(half - std::fabs(float(y) + 0.5F - middle) + 0.5F, 0.0F, 1.0F);
        auto *out = &painted[(y * width + x) * 4U];
        const auto *ink = &native[(std::size_t(top) * kSide + x / scale) * 4U];
        for (std::size_t c = 0; c < 3U; ++c) out[c] = std::uint8_t(std::lround(float(out[c]) + (float(ink[c]) - float(out[c])) * cover));
        out[3] = std::max(out[3], std::uint8_t(std::lround(cover * 255.0F)));
      }
    top = bottom;
  }
}

void UseSharpSheets(TitlePlayUi::FileReader read, std::uint8_t systemLanguage, std::function<std::vector<std::uint8_t>()> plates) {
  const auto known = std::async(std::launch::async, [read = std::move(read), systemLanguage] {
                       try {
                         return ReadSheets(read, systemLanguage);
                       } catch (const std::exception &exception) {
                         std::cerr << "The screens' pictures stay as they are: " << exception.what() << "\n";
                         return std::vector<Known>{};
                       }
                     }).share();
  const auto ahead = std::make_shared<Ahead>(known);
  Oot3d::Renderer::SetSheetLibrary(
      {[known, ahead](std::span<const std::uint8_t> native, std::uint32_t width, std::uint32_t height) -> std::uint32_t {
         const auto &sheets = known.get();
         for (std::size_t index = 0; index < sheets.size(); ++index)
           if (sheets[index].Width == width && sheets[index].Height == height && Same(sheets[index].Bytes, native)) {
             const auto &name = sheets[index].Name;
             if (name.starts_with("menu_startup"))
               for (const auto *next : {"menu_file_select", "menu_common_parts00", "ascii_8x16"}) ahead->Start(next);
             if (name.starts_with("menu_file_select")) ahead->Start("hud_patrs");
             return std::uint32_t(index) + 1U;
           }
         return 0U;
       },
       [known, plates = std::move(plates)](std::uint32_t sheet, std::span<const std::uint8_t> native, std::vector<std::uint8_t> &large,
                                          std::uint32_t scale) {
         const auto &drawn = known.get()[sheet - 1U];
         if (drawn.Name.starts_with("ascii_8x16")) PaintDates(large, drawn.Width, scale);
         if (!drawn.Name.starts_with("plate")) return;
         auto painted = plates();
         if (painted.size() != large.size()) return;
         PaintPlates(native, painted, scale);
         large = std::move(painted);
       },
       [ahead](std::uint32_t sheet) { return ahead->Take(sheet); },
       [known](std::uint32_t sheet) -> std::span<const std::uint8_t> {
         const auto &sheets = known.get();
         return sheet <= sheets.size() ? std::span<const std::uint8_t>(sheets[sheet - 1U].Bytes) : std::span<const std::uint8_t>{};
       }});
}

} // namespace Oot3dNativeGame::Mm3dPlay
