# Hourfall branding (Majora's Mask 3D)

Artwork drawn for Hourfall with the Blender and Python scripts in `sources/`,
the counterpart of `tools/triaevum_release/branding/README.md` (Hourwood), whose
generator, sizes and consumers it shares.

| Master | What it is | Used as |
| --- | --- | --- |
| `masters/game_icon.png` (1024 px) | A dark fairy in a red glow between two violet enamel trees, set in gold | The game's icon: `Hourfall.exe` (`mm3d_windows.rc`, `TRIAEVUM_PRODUCT_TITLE=mm3d`) and its window (`TitleSession::WindowIcon`) |
| `masters/forge_icon.png` (1024 px) | The same fairy between brown wood, set in silver | The launcher's icon: `HourwoodLauncher.exe` built with `--features title-mm3d`, its window |
| `masters/forge_background.jpg` (1672x941) | A town at night with the fairy over its clock tower | The launcher window's background with `title-mm3d` |

To draw them again (Blender 5.3, from `sources/`; `INK` is
`tools/triaevum_release/branding/sources`):

    blender -b --factory-startup -P emblem_tael.py -- OUT/emblem 2048 40
    python INK/ink.py OUT/emblem OUT/emblem.png
    blender -b --factory-startup -P scene_tael.py -- OUT/scene 2508 28
    python INK/sceneink.py OUT/scene OUT/scene.png red

`forest.py` holds the ground, leaves and sky that the town shares with
Hourwood's first forest. The fairies are drawn after characters of Nintendo's
*The Legend of Zelda*; nothing here grants rights in Nintendo trademarks
(`LICENSE_SCOPE.md`, "Excluded material").

## Derived files

Never edit these by hand; change a master and regenerate:

    python -I tools/triaevum_release/branding/generate_branding.py --title mm3d
    python -I tools/triaevum_release/branding/generate_branding.py --title mm3d --import-sources DIR

`--import-sources DIR` rebuilds the masters exactly as for OoT3D: the emblems
are cropped to their art with a 2 % margin, the near-transparent haze
(alpha < 12) is cleared and they are scaled to 1024 px; the background is
stored as a JPEG (quality 90, 4:4:4). Output bytes are stable for one
Pillow/zlib version (generated with Pillow 10.4.0, Python 3.13.8).

| Output | Sizes | Consumer |
| --- | --- | --- |
| `windows/triaevum.ico` | 16, 20, 24, 32, 40, 48, 64, 128, 256 (PNG at 256) | `mm3d_windows.rc`, chosen in `CMake/oot3d/game.cmake` by `TRIAEVUM_PRODUCT_TITLE=mm3d` (default `oot3d`: `tools/oot3d/native_game_runtime/triaevum_windows.rc`); SDL gives the game window the executable's first icon on Windows |
| `windows/forge.ico` | same | `tools/triaevum_forge/crates/forge-desktop/build.rs` and `forge-update-helper/build.rs` (`triaevum-update-helper.exe`) with the `title-mm3d` feature (`embed_windows_icon`) |
| `forge/forge_window_icon.png` | 256 | The MM3D Forge's window icon (`theme.rs`, `#[cfg(feature = "title-mm3d")]`) |
| `mm3d_window_icon_rgba.inc` | 64x64 RGBA | `titles/mm3d/adapter/mm3d_window_icon.cpp` (`Mm3dWindowIcon`), returned by the MM3D title session's `WindowIcon()`; the host passes it to `Fast::WindowIconImage` / `SDL_SetWindowIcon` (X11, macOS) |

Linux (owner decisions 2026-11-08, LINUX lane round 10): `linux/hicolor/<N>x<N>/apps/`
holds `io.github.coccofresco.TriAevum.MM3D.png` and `.Forge.png` at 64, 128, 256 and 512
(the MM product's application ID, forge-catalog `title.rs` `MM3D.package_identity`),
consumed by `appimage_package.py --title mm3d` with the desktop entry
`titles/mm3d/linux/appimage/io.github.coccofresco.TriAevum.MM3D.desktop`
("TriAevum — Moonfall Curse"; `Exec=AppRun`, the bundled Forge that plays the
installed game, as OoT3D's entry). The MM Flatpak manifest is not made yet
(the per-title Flatpak is in the LINUX lane's gap list).

Not generated for MM3D:

- Android launcher icons: Android is owner-deferred.

## The Forge window

The MM3D Forge uses the same theme, panels and crop rule as OoT3D's
(`crates/forge-desktop/src/theme.rs`): the background covers the window
without stretching; on a wide window the page panel keeps 62 % of the width
and the subject shows beside it; on a narrow or tall one it stays near the
right edge behind the translucent panel. The subject is the clock tower's
face, anchored at (0.84, 0.40) of the art (OoT3D: the sword at
(0.775, 0.45)); the falling moon sits above and left of it (about
(0.60, 0.15)) and shows on wide windows above the panel's right edge, partly
behind it.

The WCAG AA test (`text_on_the_page_panel_meets_wcag_aa_over_the_brightest_art`)
runs against the MM3D art under `--features title-mm3d`: its brightest pixel
is pure white (the sun behind the town wall), the same worst case as OoT3D's,
so the ratios are identical (body text 11.44:1, lowest error text on an
error-tinted card 4.88:1). The shared theme was not changed.

## Owner decisions (2026-11-08)

1. Product executable name: the installed MM3D game is `Hourfall.exe`
   (OoT3D: `Echoes_of_Time.exe`), a title fact in `titles/mm3d/product.json`.
   The build output and the package member stay `runtime/TriAevum.exe`; the
   MM3D Forge (`title-mm3d`, `forge-catalog` `WINDOWS_PRODUCT_EXECUTABLE`)
   renames it when it installs the title and removes an older root
   `TriAevum.exe`. The launch profile follows the name
   (`data/Hourfall.launch.json`). The Forge executable keeps its name
   (`TriAevumForge.exe`).
2. `triaevum-update-helper` is built per title: with `title-mm3d` it embeds
   this folder's `windows/forge.ico` (the steel mask); by default it keeps
   OoT3D's Forge icon.
3. The MM3D Forge background crop stays anchored on the clock tower (focus
   `FOCUS = (0.84, 0.40)` in `forge-desktop/src/theme.rs`, `title-mm3d`), as
   confirmed by the owner; no change.
