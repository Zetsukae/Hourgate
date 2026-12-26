#include "oot3d_menu_pages.h"

#include "stb_image.h"

#include <algorithm>
#include <future>
#include <memory>
#include <mutex>

namespace Oot3dNativeGame::Menu {
namespace {

using Pixels = oot3d::ui::UiTexturePixels;
using Decoded = std::unique_ptr<stbi_uc, decltype(&stbi_image_free)>;

Decoded Read(std::span<const unsigned char> bytes, int channels, int& width, int& height) {
    int found = 0;
    return {bytes.empty() ? nullptr : stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width, &height, &found, channels),
            &stbi_image_free};
}

Pixels Decode(std::size_t index) {
    const auto& picture = PageData::kAll[index];
    int width = 0, height = 0, coverWidth = 0, coverHeight = 0;
    const auto color = Read(picture.Color, 4, width, height);
    const auto cover = Read(picture.Coverage, 1, coverWidth, coverHeight);
    if (!color && !cover) return {};
    if (color && cover && (width != coverWidth || height != coverHeight)) return {};
    Pixels pixels;
    pixels.width = static_cast<std::uint16_t>(color ? width : coverWidth);
    pixels.height = static_cast<std::uint16_t>(color ? height : coverHeight);
    const std::size_t count = static_cast<std::size_t>(pixels.width) * pixels.height;
    if (color) pixels.rgba8.assign(color.get(), color.get() + count * 4U);
    else pixels.rgba8.resize(count * 4U);
    for (std::size_t at = 0; cover && at < count; ++at) {
        auto* texel = &pixels.rgba8[at * 4U];
        const int level = cover.get()[at];
        texel[3] = static_cast<std::uint8_t>(level);
        if (color) continue;
        // A cursor: its frame is white, the glow around it blue.
        const int white = std::clamp(level - 204, 0, 51);
        texel[0] = static_cast<std::uint8_t>(150 + 105 * white / 51);
        texel[1] = static_cast<std::uint8_t>(180 + 75 * white / 51);
        texel[2] = 255;
    }
    return pixels;
}

std::mutex gMutex;
std::array<std::future<Pixels>, PageData::kPictures> gReady;
bool gStarted = false;

} // namespace

std::optional<std::size_t> PageIndex(std::string_view name) noexcept {
    for (std::size_t index = 0; index < PageData::kAll.size(); ++index)
        if (PageData::kAll[index].Name == name) return index;
    return std::nullopt;
}

void PreparePages(bool majora) {
    const std::lock_guard lock(gMutex);
    if (gStarted) return;
    gStarted = true;
    for (std::size_t index = 0; index < gReady.size(); ++index) {
        const auto name = PageData::kAll[index].Name;
        const bool page = name.starts_with("triaevum/menu/page_") && name != kPageSystem;
        if (name == kPlateSheet || name == kFileSheet || (page && (name.find("majora") != name.npos) != majora)) continue;
        gReady[index] = std::async(std::launch::async, Decode, index);
    }
}

bool TakePage(std::size_t index, Pixels& pixels) {
    std::future<Pixels> ready;
    {
        const std::lock_guard lock(gMutex);
        ready = std::move(gReady[index]);
    }
    pixels = ready.valid() ? ready.get() : Decode(index);
    return !pixels.rgba8.empty();
}

} // namespace Oot3dNativeGame::Menu
