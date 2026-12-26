#pragma once

#include "oot3d_native_font_coverage.h"
#include "oot3d_native_pica_submission.h"
#include "oot3d_native_a32_memory.h"

#include <filesystem>
#include <string>
#include <unordered_map>

namespace Oot3dNativeGame {

// The native A4 glyph blitter is shared by static and dynamic QBF atlases.
inline constexpr std::uint32_t kNativeQbfA4Blit = 0x002d2504;

class NativeHdFontRuntime {
  public:
    bool Load(const std::filesystem::path& path, std::string* error);
    // The game's own font instead of a prepared pack.
    bool LoadNative(std::vector<std::uint8_t> qbf, std::string* error);
    // Draws every letter anew (NativeFontCoverage::Paint).
    bool Paint(std::uint32_t density, const NativeFontCoverage::Painter& painter);
    // The same for a pack of finished sheets: the game's own GZFX font says
    // which letter stands in which cell, and how far it reaches.
    bool PaintSheets(std::span<const std::uint8_t> gzfx, std::uint32_t density, const NativeFontCoverage::Painter& painter);
    void ObserveBlit(const oot3d::recomp::a32::GuestState& state, NativeA32Memory& memory);
    void Reset();
    bool NeedsBlitObserver() const noexcept { return !mFonts.empty(); }
    void SetOutputHeight(std::uint32_t height) { mOutputHeight = height; }
    void Resolve(const Oot3dPicaPhysicalMemoryView& memory,
                 const Oot3dPicaTextureState& texture, Oot3dPicaResourceSnapshot& resource);
    std::uint64_t Blits = 0, Rebuilds = 0, Replacements = 0;

  private:
    struct Surface;
    // Letters nobody saw being drawn (a state was loaded): the sheet's cells
    // that hold exactly the pixels of a letter of the font.
    void RecogniseLetters(Surface& surface, std::span<const std::uint8_t> native) const;
    struct Font {
        std::vector<std::uint8_t> Native;
        NativeFontCoverage Coverage;
        // Every drawn letter's native cell, row by row, with its offset.
        std::unordered_map<std::string, std::uint32_t> Letters;
    };
    struct Placement {
        std::size_t FontIndex;
        std::uint32_t Offset, X, Y;
    };
    struct Surface {
        std::uint32_t Width = 0, Height = 0;
        std::vector<Placement> Placements;
        std::vector<std::uint8_t> LastNative;
        std::shared_ptr<const std::vector<std::uint8_t>> Encoded;
        std::uint32_t Density = 0;
        std::uint64_t ContentHash = 0;
        bool Dirty = true;
    };
    struct StaticAtlas {
        std::uint32_t Width = 0, Height = 0, Density = 0;
        std::vector<std::uint8_t> Native;
        std::shared_ptr<const std::vector<std::uint8_t>> Coverage;
        std::uint64_t Hash = 0;
    };
    std::vector<StaticAtlas> mStaticAtlases;
    std::vector<Font> mFonts;
    std::unordered_map<std::uint32_t, Surface> mSurfaces;
    std::uint32_t mOutputHeight = 0;
};
} // namespace Oot3dNativeGame
