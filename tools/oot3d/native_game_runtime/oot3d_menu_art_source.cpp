#include "oot3d_menu_art_source.h"

#include "oot3d/renderer/azahar_texture_pack.h"
#include "oot3d/renderer/pica_texture_decode.h"
#include "oot3d_game_language.h"

#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>

namespace Oot3dNativeGame {
namespace {

struct NativePicture {
  uint16_t Width = 0, Height = 0;
  uint8_t Format = 0; // PICA
  std::vector<uint8_t> Bytes;
  std::shared_ptr<const std::vector<uint8_t>> Rgba8;
};

uint32_t Little(const std::vector<uint8_t> &data, size_t at, size_t bytes) {
  if (at > data.size() || data.size() - at < bytes)
    throw std::runtime_error("truncated CTXB");
  uint32_t value = 0;
  for (size_t i = 0; i < bytes; ++i)
    value |= uint32_t(data[at + i]) << (8U * i);
  return value;
}

// The first texture of a CTXB file.
NativePicture ReadCtxb(const std::vector<uint8_t> &data) {
  if (Little(data, 0, 4) != 0x62787463U) // "ctxb"
    throw std::runtime_error("not a CTXB");
  const size_t record = size_t(Little(data, 16, 4)) + 12U;
  const size_t pixels = size_t(Little(data, 20, 4)) + Little(data, record + 16U, 4);
  const size_t size = Little(data, record, 4);
  NativePicture picture;
  picture.Width = static_cast<uint16_t>(Little(data, record + 8U, 2));
  picture.Height = static_cast<uint16_t>(Little(data, record + 10U, 2));
  switch (Little(data, record + 12U, 2) | Little(data, record + 14U, 2) << 16U) {
  case 0x80336752U: picture.Format = 4; break;  // RGBA4444
  case 0x0000675AU: picture.Format = 12; break; // ETC1
  case 0x0000675BU: picture.Format = 13; break; // ETC1A4
  default: throw std::runtime_error("unknown CTXB format");
  }
  if (pixels > data.size() || data.size() - pixels < size)
    throw std::runtime_error("truncated CTXB");
  picture.Bytes.assign(data.begin() + static_cast<std::ptrdiff_t>(pixels),
                       data.begin() + static_cast<std::ptrdiff_t>(pixels + size));
  std::vector<uint8_t> rgba8;
  std::string error;
  if (!Oot3d::Renderer::DecodePicaTextureRgba8(picture.Format, picture.Width, picture.Height,
                                               picture.Bytes, rgba8, &error))
    throw std::runtime_error(error);
  picture.Rgba8 = std::make_shared<const std::vector<uint8_t>>(std::move(rgba8));
  return picture;
}

std::optional<Menu::MenuArtPicture> Resolve(const std::optional<NativePicture> &native, bool &waiting) {
  if (!native)
    return std::nullopt;
  using State = Oot3d::Renderer::AzaharTextureResolveState;
  const auto result = Oot3d::Renderer::AzaharTexturePackRuntime::Instance().ResolveOrQueue(
      {native->Width, native->Height, native->Format, 0U, native->Bytes, *native->Rgba8});
  if (result.State == State::Ready && result.Replacement && result.Replacement->Rgba8)
    return Menu::MenuArtPicture{result.Replacement->Width, result.Replacement->Height, result.Replacement->Rgba8};
  waiting = waiting || result.State == State::Pending;
  return Menu::MenuArtPicture{native->Width, native->Height, native->Rgba8};
}

} // namespace

std::function<Menu::MenuArtSources()>
MakeGameMenuArtSource(const std::filesystem::path &romfs, uint64_t offset, uint64_t size,
                      const std::vector<std::string> &folders) {
  struct Pictures {
    std::optional<NativePicture> Ocarina;
  };
  auto pictures = std::make_shared<Pictures>();
  const std::string ocarina = "menu_okarina_parts00.ctxb";
  try {
    const auto files = ReadGameMenuFiles(romfs, offset, size, folders, {ocarina});
    const auto read = [&](const std::string &name, std::optional<NativePicture> &out) {
      if (const auto found = files.find(name); found != files.end())
        out = ReadCtxb(found->second);
    };
    read(ocarina, pictures->Ocarina);
  } catch (const std::exception &error) {
    std::cerr << "In-game menu art: " << error.what() << "; the song sheet has no clef\n";
  }
  return [pictures] {
    Menu::MenuArtSources sources;
    sources.OcarinaPage = Resolve(pictures->Ocarina, sources.Provisional);
    return sources;
  };
}

} // namespace Oot3dNativeGame
