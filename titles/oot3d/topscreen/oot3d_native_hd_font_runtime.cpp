#include "oot3d_native_hd_font_runtime.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <nlohmann/json.hpp>
#include <zip.h>

namespace Oot3dNativeGame {
namespace {
constexpr std::size_t kMaxFontBytes = 32U * 1024U * 1024U;
std::size_t Pixel(std::uint32_t x, std::uint32_t y, std::uint32_t width) {
    const auto morton = [](std::uint32_t v) { return (v & 1U) | ((v & 2U) << 1U) | ((v & 4U) << 2U); };
    return ((y / 8) * (width / 8) + x / 8) * 64 + morton(x & 7U) + 2 * morton(y & 7U);
}
std::uint8_t ReadA4(std::span<const std::uint8_t> bytes, std::size_t pixel) {
    return (bytes[pixel / 2] >> ((pixel & 1U) * 4)) & 15U;
}
void WriteA4(std::vector<std::uint8_t>& bytes, std::size_t pixel, std::uint8_t value) {
    const auto shift = (pixel & 1U) * 4;
    bytes[pixel / 2] = (bytes[pixel / 2] & ~(15U << shift)) | (value << shift);
}
std::uint8_t ReadGlyph(std::span<const std::uint8_t> font, std::size_t offset, std::size_t pixel) {
    return (font[offset + pixel / 2] >> ((1 - (pixel & 1U)) * 4)) & 15U;
}
void IndexLetters(std::span<const std::uint8_t> native, const NativeFontCoverage& coverage,
                  std::unordered_map<std::string, std::uint32_t>& letters) {
    const std::size_t pixels = std::size_t(coverage.LogicalWidth()) * coverage.LogicalHeight();
    const std::size_t first = 16U + (native[4] | (std::size_t(native[5]) << 8U)) * 8U;
    for (std::size_t offset = first; offset + pixels / 2 <= native.size(); offset += pixels / 2) {
        if (coverage.Glyph(static_cast<std::uint32_t>(offset)).empty()) continue;
        std::string cell(pixels, '\0');
        for (std::size_t i = 0; i < pixels; ++i) cell[i] = static_cast<char>(ReadGlyph(native, offset, i));
        if (cell.find_first_not_of('\0') != std::string::npos)
            letters.emplace(std::move(cell), static_cast<std::uint32_t>(offset));
    }
}
std::vector<std::uint8_t> ReadZip(zip_t* zip, const std::string& name) {
    zip_stat_t info{};
    if (zip_stat(zip, name.c_str(), 0, &info) != 0 || info.size > kMaxFontBytes)
        throw std::runtime_error("missing or oversized HD font entry: " + name);
    auto* file = zip_fopen(zip, name.c_str(), 0);
    if (!file) throw std::runtime_error("cannot read HD font entry");
    std::vector<std::uint8_t> data(static_cast<std::size_t>(info.size));
    const auto count = zip_fread(file, data.data(), data.size());
    zip_fclose(file);
    if (count < 0 || static_cast<std::size_t>(count) != data.size()) throw std::runtime_error("truncated HD font entry");
    return data;
}
}

bool NativeHdFontRuntime::Load(const std::filesystem::path& path, std::string* error) {
    const auto utf8 = path.u8string();
    const std::string name(reinterpret_cast<const char*>(utf8.data()), utf8.size());
    auto* zip = zip_open(name.c_str(), ZIP_RDONLY, nullptr);
    if (!zip) { if (error) *error = "cannot open HD font coverage pack"; return false; }
    try {
        const auto bytes = ReadZip(zip, "manifest.json");
        const auto manifest = nlohmann::json::parse(bytes);
        if (manifest.at("format") == "triaevum_static_font_coverage_v1") {
            const auto& sheets = manifest.at("sheets");
            if (!sheets.is_array() || sheets.empty() || sheets.size() > 16)
                throw std::runtime_error("invalid static font sheets");
            std::vector<StaticAtlas> atlases;
            for (const auto& sheet : sheets) {
                for (const auto* key : {"width", "height", "density"})
                    if (!sheet.at(key).is_number_unsigned())
                        throw std::runtime_error("static font extent must be an unsigned integer");
                StaticAtlas atlas;
                atlas.Width = sheet.at("width").get<std::uint32_t>();
                atlas.Height = sheet.at("height").get<std::uint32_t>();
                atlas.Density = sheet.at("density").get<std::uint32_t>();
                if (!atlas.Width || !atlas.Height || atlas.Width > 1024 || atlas.Height > 1024 ||
                    atlas.Width % 8 || atlas.Height % 8 || atlas.Density < 2 || atlas.Density > 4)
                    throw std::runtime_error("invalid static font extent");
                atlas.Native = ReadZip(zip, sheet.at("native_file").get<std::string>());
                auto coverage = ReadZip(zip, sheet.at("coverage_file").get<std::string>());
                const auto pixels = size_t(atlas.Width) * atlas.Height;
                if (atlas.Native.size() != pixels / 2 || coverage.size() != pixels * atlas.Density * atlas.Density / 2)
                    throw std::runtime_error("static font coverage extent mismatch");
                atlas.Hash = HashOot3dPicaSnapshot(coverage);
                atlas.Coverage = std::make_shared<const std::vector<std::uint8_t>>(std::move(coverage));
                atlases.push_back(std::move(atlas));
            }
            mFonts.clear(); mStaticAtlases = std::move(atlases); Reset();
            zip_close(zip); return true;
        }
        if (manifest.at("format") != "oot3d_qbf_coverage_v1" || manifest.at("fonts").size() > 8)
            throw std::runtime_error("invalid HD font manifest");
        std::vector<Font> fonts;
        for (const auto& entry : manifest.at("fonts")) {
            Font font;
            font.Native = ReadZip(zip, entry.at("native_file").get<std::string>());
            const auto hd = ReadZip(zip, entry.at("coverage_file").get<std::string>());
            std::string reason;
            if (!font.Coverage.Load(font.Native, hd, &reason)) throw std::runtime_error(reason);
            IndexLetters(font.Native, font.Coverage, font.Letters);
            fonts.push_back(std::move(font));
        }
        if (fonts.empty()) throw std::runtime_error("empty HD font pack");
        mFonts = std::move(fonts);
        mStaticAtlases.clear();
        Reset();
        zip_close(zip);
        return true;
    } catch (const std::exception& exception) {
        zip_close(zip);
        if (error) *error = exception.what();
        return false;
    }
}

bool NativeHdFontRuntime::LoadNative(std::vector<std::uint8_t> qbf, std::string* error) {
    Font font;
    font.Native = std::move(qbf);
    if (!font.Coverage.Load(font.Native, font.Native, error)) return false;
    IndexLetters(font.Native, font.Coverage, font.Letters);
    mFonts.clear();
    mFonts.push_back(std::move(font));
    mStaticAtlases.clear();
    Reset();
    return true;
}

bool NativeHdFontRuntime::PaintSheets(std::span<const std::uint8_t> gzfx, std::uint32_t density,
                                      const NativeFontCoverage::Painter& painter) {
    const auto half = [&](std::size_t at) { return std::uint32_t(gzfx[at] | gzfx[at + 1U] << 8U); };
    const auto word = [&](std::size_t at) { return half(at) | half(at + 2U) << 16U; };
    if (!painter || density == 0U || density > 16U || mStaticAtlases.empty() || gzfx.size() < 48U || gzfx.size() > kMaxFontBytes ||
        !std::equal(gzfx.begin(), gzfx.begin() + 4, "GZFX")) return false;
    const std::uint32_t header = half(8U), pageBytes = half(10U), letterBytes = half(12U), pages = word(16U), count = word(20U);
    const std::uint32_t cellWidth = half(38U), cellHeight = half(40U);
    if (pages != mStaticAtlases.size() || count == 0U || count > 65536U || header < 48U || pageBytes < 8U || letterBytes < 12U ||
        cellWidth == 0U || cellHeight == 0U || cellWidth > 128U || cellHeight > 128U ||
        std::size_t(header) + std::size_t(pages) * pageBytes + std::size_t(count) * letterBytes > gzfx.size()) return false;
    const auto place = [](std::uint32_t x, std::uint32_t y, std::uint32_t width) {
        const auto spread = [](std::uint32_t v) { return (v & 1U) | (v & 2U) << 1U | (v & 4U) << 2U; };
        return std::size_t(y / 8U * (width / 8U) + x / 8U) * 64U + spread(x & 7U) + 2U * spread(y & 7U);
    };
    const auto width = cellWidth * density, height = cellHeight * density;
    std::vector<std::vector<std::uint8_t>> sheets;
    for (const auto& atlas : mStaticAtlases) sheets.emplace_back(std::size_t(atlas.Width) * atlas.Height * density * density / 2U);
    std::vector<std::uint8_t> letter;
    std::unordered_map<std::uint32_t, bool> drawn;
    for (std::uint32_t index = 0; index < count; ++index) {
        const auto record = std::size_t(header) + std::size_t(pages) * pageBytes + std::size_t(index) * letterBytes;
        const auto page = half(record + 6U), cell = half(record + 10U);
        if (page >= pages) return false;
        // The first letter of a shared cell draws it.
        if (!drawn.emplace(page << 16U | cell, true).second) continue;
        const auto& atlas = mStaticAtlases[page];
        const auto left = (cell & 255U) * cellWidth, top = (cell >> 8U) * cellHeight;
        if (left + cellWidth > atlas.Width || top + cellHeight > atlas.Height) return false;
        letter.assign(std::size_t(width) * height, 0U);
        if (!painter(word(record), float(half(record + 8U)), float(half(record + 4U)), width, height, letter)) {
            // A sign the painter does not know: its own pixels, with round edges.
            const auto at = [&](int x, int y) {
                if (x < 0 || y < 0 || x >= int(cellWidth) || y >= int(cellHeight)) return 0.0F;
                const auto pixel = place(left + std::uint32_t(x), top + std::uint32_t(y), atlas.Width);
                return float(atlas.Native[pixel / 2U] >> pixel % 2U * 4U & 15) / 15.0F;
            };
            for (std::uint32_t y = 0; y < height; ++y)
                for (std::uint32_t x = 0; x < width; ++x) {
                    const float u = (float(x) + 0.5F) / float(density) - 0.5F, v = (float(y) + 0.5F) / float(density) - 0.5F;
                    const int column = int(std::floor(u)), row = int(std::floor(v));
                    const float s = u - float(column), t = v - float(row);
                    const float value = (at(column, row) * (1.0F - s) + at(column + 1, row) * s) * (1.0F - t) +
                                        (at(column, row + 1) * (1.0F - s) + at(column + 1, row + 1) * s) * t;
                    const float edge = std::clamp((value - 0.32F) / 0.36F, 0.0F, 1.0F);
                    letter[std::size_t(y) * width + x] = std::uint8_t(std::lround(edge * edge * (3.0F - 2.0F * edge) * 255.0F));
                }
        }
        auto& sheet = sheets[page];
        for (std::uint32_t y = 0; y < height; ++y)
            for (std::uint32_t x = 0; x < width; ++x) {
                const auto pixel = place(left * density + x, top * density + y, atlas.Width * density);
                const auto value = (std::uint32_t(letter[std::size_t(y) * width + x]) + 8U) / 17U;
                sheet[pixel / 2U] |= std::uint8_t(value << pixel % 2U * 4U);
            }
    }
    for (std::size_t page = 0; page < pages; ++page) {
        auto& atlas = mStaticAtlases[page];
        atlas.Density = density;
        atlas.Hash = HashOot3dPicaSnapshot(sheets[page]);
        atlas.Coverage = std::make_shared<const std::vector<std::uint8_t>>(std::move(sheets[page]));
    }
    Reset();
    return true;
}

bool NativeHdFontRuntime::Paint(std::uint32_t density, const NativeFontCoverage::Painter& painter) {
    auto fonts = mFonts;
    for (auto& font : fonts)
        if (!font.Coverage.Paint(font.Native, density, painter)) return false;
    mFonts = std::move(fonts);
    Reset();
    return !mFonts.empty();
}

void NativeHdFontRuntime::RecogniseLetters(Surface& surface, std::span<const std::uint8_t> native) const {
    for (std::size_t index = 0; index < mFonts.size(); ++index) {
        const auto& font = mFonts[index];
        const auto w = font.Coverage.LogicalWidth(), h = font.Coverage.LogicalHeight();
        std::vector<Placement> letters;
        std::size_t drawn = 0;
        std::string cell(std::size_t(w) * h, '\0');
        for (std::uint32_t top = 0; top + h <= surface.Height; top += h)
            for (std::uint32_t left = 0; left + w <= surface.Width; left += w) {
                for (std::uint32_t i = 0; i < w * h; ++i)
                    cell[i] = static_cast<char>(ReadA4(native, Pixel(left + i % w, top + i / w, surface.Width)));
                if (cell.find_first_not_of('\0') == std::string::npos) continue;
                ++drawn;
                if (const auto letter = font.Letters.find(cell); letter != font.Letters.end())
                    letters.push_back({index, letter->second, left, top});
            }
        // Another picture may hold one cell that looks like a dot.
        if (letters.size() * 2 <= drawn) continue;
        for (const auto& letter : letters) {
            const auto known = std::find_if(surface.Placements.begin(), surface.Placements.end(),
                [&](const auto& p) { return p.X == letter.X && p.Y == letter.Y; });
            if (known == surface.Placements.end()) surface.Placements.push_back(letter);
            else *known = letter;
        }
    }
}

void NativeHdFontRuntime::Reset() { mSurfaces.clear(); }

void NativeHdFontRuntime::ObserveBlit(const oot3d::recomp::a32::GuestState& state,
                                    NativeA32Memory& memory) {
    // AAPCS: owner, destination, atlas width/height in r0-r3; the source glyph,
    // cell width/height and placement follow on the stack. Guest memory is read-only.
    std::uint32_t args[5]{};
    if (!memory.ReadBytes(state.r[13], std::span(reinterpret_cast<std::uint8_t*>(args), sizeof(args)))) return;
    const auto width = state.r[2], height = state.r[3];
    if (!width || !height || width > 1024 || height > 1024 || width % 8 || height % 8 ||
        args[3] > width || args[4] > height || args[1] > width - args[3] || args[2] > height - args[4]) return;
    for (std::size_t index = 0; index < mFonts.size(); ++index) {
        const auto& font = mFonts[index];
        if (args[1] != font.Coverage.LogicalWidth() || args[2] != font.Coverage.LogicalHeight()) continue;
        // Both regular and ruby font slots exist; only an exact validated QBF
        // image is accepted, so reused pointers cannot inherit a font identity.
        for (const auto slot : {0x10U, 0x14U}) {
            std::uint32_t object = 0, qbf = 0;
            if (!memory.Read32(state.r[0] + slot, &object) || !object ||
                !memory.Read32(object + 4, &qbf) || !qbf || args[0] < qbf) continue;
            const auto* source = memory.GetReadPointer(qbf, font.Native.size());
            if (!source || std::memcmp(source, font.Native.data(), font.Native.size()) != 0) continue;
            const auto offset = args[0] - qbf;
            if (font.Coverage.Glyph(offset).empty()) continue;
            if (mSurfaces.size() >= 128 && !mSurfaces.contains(state.r[1])) mSurfaces.clear();
            auto& surface = mSurfaces[state.r[1]];
            if (surface.Width != width || surface.Height != height) surface = {};
            surface.Width = width; surface.Height = height;
            auto existing = std::find_if(surface.Placements.begin(), surface.Placements.end(),
                [&](const auto& p) { return p.X == args[3] && p.Y == args[4]; });
            const Placement placement{index, offset, args[3], args[4]};
            if (existing == surface.Placements.end()) {
                if (surface.Placements.size() >= 4096) surface.Placements.clear();
                surface.Placements.push_back(placement);
                surface.Dirty = true;
            } else if (existing->FontIndex != index || existing->Offset != offset) {
                *existing = placement; surface.Dirty = true;
            }
            ++Blits;
            return;
        }
    }
}

void NativeHdFontRuntime::Resolve(const Oot3dPicaPhysicalMemoryView& memory,
                                  const Oot3dPicaTextureState& texture,
                                  Oot3dPicaResourceSnapshot& resource) {
    if (mOutputHeight < 480 || texture.Format != 11 || texture.MaxMipLevel != 0) return;
    const auto native = resource.ResolvedBytes();
    // Static title-native atlases (MM GZFX) need no OoT blit PC or guest
    // pointer cache. Exact full source bytes bind coverage to the native asset;
    // address reuse/state restore cannot transfer that identity to other data.
    for (const auto& atlas : mStaticAtlases) {
        if (texture.Width != atlas.Width || texture.Height != atlas.Height ||
            native.size() != atlas.Native.size() ||
            !std::equal(native.begin(), native.end(), atlas.Native.begin())) continue;
        resource.SharedBytes = atlas.Coverage; resource.Bytes.clear();
        resource.ReplacementWidth = static_cast<std::uint16_t>(atlas.Width * atlas.Density);
        resource.ReplacementHeight = static_cast<std::uint16_t>(atlas.Height * atlas.Density);
        resource.ContentHash = resource.BaseLevelContentHash = atlas.Hash;
        resource.ContentHashAvailable = resource.BaseLevelContentHashAvailable = true;
        ++Replacements;
        return;
    }
    const auto guest = memory.Translate(texture.PhysicalAddress, native.size());
    if (!guest) return;
    auto found = mSurfaces.find(*guest);
    if (found == mSurfaces.end()) {
        // Native text uploads may copy the heap atlas into linear GPU memory.
        // Require full byte identity with an observed owner, not a font hash
        // guessed from a finished image. Glyph provenance still comes from blits.
        for (auto it = mSurfaces.begin(); it != mSurfaces.end(); ++it) {
            if (it->second.Width != texture.Width || it->second.Height != texture.Height) continue;
            const auto source = memory.ViewGuest(it->first, native.size());
            if (source.size() == native.size() && std::equal(native.begin(), native.end(), source.begin())) {
                found = it;
                break;
            }
        }
    }
    if (found == mSurfaces.end()) {
        if (mFonts.empty() || !texture.Width || !texture.Height || texture.Width % 8 || texture.Height % 8 ||
            native.size() != std::size_t(texture.Width) * texture.Height / 2) return;
        if (mSurfaces.size() >= 128) mSurfaces.clear();
        found = mSurfaces.emplace(*guest, Surface{}).first;
        found->second.Width = texture.Width; found->second.Height = texture.Height;
    }
    auto& surface = found->second;
    if (native.size() != std::size_t(texture.Width) * texture.Height / 2) return;
    if (surface.Width != texture.Width || surface.Height != texture.Height) {
        // The address now holds a sheet of another size.
        if (!texture.Width || !texture.Height || texture.Width % 8 || texture.Height % 8) return;
        surface = {};
        surface.Width = texture.Width; surface.Height = texture.Height;
    }
    if (surface.Dirty || surface.LastNative.size() != native.size() ||
        !std::equal(native.begin(), native.end(), surface.LastNative.begin())) {
        surface.Encoded.reset();
        RecogniseLetters(surface, native);
        std::vector<const Placement*> valid;
        std::uint32_t density = 0;
        for (const auto& p : surface.Placements) {
            const auto& font = mFonts[p.FontIndex];
            const auto w = font.Coverage.LogicalWidth(), h = font.Coverage.LogicalHeight();
            bool matches = true;
            for (std::uint32_t y = 0; matches && y < h; ++y)
                for (std::uint32_t x = 0; x < w; ++x) {
                    const auto value = (font.Native[p.Offset + (y * w + x) / 2] >> ((1 - (x & 1U)) * 4)) & 15U;
                    if (ReadA4(native, Pixel(p.X + x, p.Y + y, surface.Width)) != value) { matches = false; break; }
                }
            if (matches && (!density || density == font.Coverage.Density())) {
                valid.push_back(&p); density = font.Coverage.Density();
            }
        }
        if (!valid.empty() && static_cast<std::uint64_t>(surface.Width) * surface.Height * density * density / 2 <= kMaxFontBytes) {
            const auto hdWidth = surface.Width * density, hdHeight = surface.Height * density;
            auto encoded = std::make_shared<std::vector<std::uint8_t>>(hdWidth * hdHeight / 2, 0);
            for (std::uint32_t y = 0; y < surface.Height; ++y)
                for (std::uint32_t x = 0; x < surface.Width; ++x) {
                    const auto value = ReadA4(native, Pixel(x, y, surface.Width));
                    if (value == 0U) continue;
                    for (std::uint32_t i = 0; i < density * density; ++i)
                        WriteA4(*encoded, Pixel(x * density + i % density, y * density + i / density, hdWidth), value);
                }
            for (const auto* p : valid) {
                const auto& font = mFonts[p->FontIndex];
                const auto glyph = font.Coverage.Glyph(p->Offset);
                const auto w = font.Coverage.LogicalWidth() * density, h = font.Coverage.LogicalHeight() * density;
                for (std::uint32_t y = 0; y < h; ++y)
                    for (std::uint32_t x = 0; x < w; ++x)
                        WriteA4(*encoded, Pixel(p->X * density + x, p->Y * density + y, hdWidth), glyph[y * w + x] / 17);
            }
            surface.Encoded = std::move(encoded);
            surface.ContentHash = HashOot3dPicaSnapshot(*surface.Encoded);
            surface.Density = density;
            ++Rebuilds;
        }
        surface.LastNative.assign(native.begin(), native.end());
        surface.Dirty = false;
    }
    if (!surface.Encoded) return;
    resource.SharedBytes = surface.Encoded;
    resource.Bytes.clear();
    resource.ReplacementWidth = static_cast<std::uint16_t>(surface.Width * surface.Density);
    resource.ReplacementHeight = static_cast<std::uint16_t>(surface.Height * surface.Density);
    resource.ContentHash = resource.BaseLevelContentHash = surface.ContentHash;
    resource.ContentHashAvailable = resource.BaseLevelContentHashAvailable = true;
    ++Replacements;
}
} // namespace Oot3dNativeGame
