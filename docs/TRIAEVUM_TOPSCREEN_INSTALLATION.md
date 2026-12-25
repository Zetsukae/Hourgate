# TopScreen textures in the base installation

TriAevum's TopScreen profile is the typed port of **SingleScreen 3.0**
(the successor of TopScreen / Single Screen Experience, by M-1 / rlgcarrot,
<https://gamebanana.com/mods/695893>). Since 2026-10-17 SingleScreen 3.0 is
integrated into TriAevum with its author's permission: the package carries its
low-resolution graphics, so installing needs nothing beyond the ROM. TopScreen
2.1.1 is no longer used (its archive is no longer published either).

## User flow

1. Select the supported decrypted `.3ds` or `.cci` ROM in Forge as before.
2. Forge verifies the precompiled module and the original game data.
3. Forge installs the SingleScreen 3.0 UI atlas and Link animations and the
   message letters shipped in the package. No download, no archive,
   no network access; only the optional HD UI texture pack is downloaded, on
   the user's request.
4. The launch profile receives the installed pack and the game is ready.

## What ships, what does not

Hourwood ships its own drawings in `resources/topscreen/hourwood/` (repository:
`runtime/triaevum_resources/topscreen/hourwood/`):

| File | Bytes | SHA-256 | Use |
|---|---|---|---|
| `custom_ui01.ctxb` | 524,360 | `5936746a308455ebddf46c6332536d304e458d438c1bd3e6029e6f1053c8a8af` | Button sheet (profile texture `oot3d/topscreen/3.0/ui_atlas`) |
| `ui_atlas.png` | 299,011 | `24e16ae6c1c19f9facc9fc20dfe5b839136da445ecd741ce27a70ad05c90af4f` | The same sheet at four times its size, used without an HD UI pack |
| `ltn16.qbf` | 409,160 | `6a6d7a523108f1732f4d8bfd02386d59372c93558993331e5e07a9939b64d216` | Message letters, EUR `message/eu` and USA `message/us` |

They are drawn by `tools/oot3d/ui_topscreen/draw_button_sheet.py` and
`tools/oot3d/decomp_support/scripts/build_message_font.py`; their notice is
`LICENSES/Hourwood-artwork.md`. The release audit accepts them only at these paths
with these hashes (`topscreen_interface_asset` role).

Not shipped:
- every file of SingleScreen, among them its Link animations: TriAevum had its
  author's permission, Hourwood does not;
- the archive's IPS patch, ExHeader and ARM payload: TriAevum reimplements the
  behavior as typed host code and never applies them;
- its `sys8.qbf`, which is not an A4 coverage font;
- the HD UI atlas (`tex1_512x256_1FAF9B5B2ADF6038_13_mip0.png`, 4096x2048), by
  chubbycubby. It comes from chubbycubby's HD UI texture pack when the user
  obtains it (`docs/TRIAEVUM_UI_TEXTURE_PACK.md`). The SingleScreen archives'
  hashes are forbidden in the package; Forge no longer downloads them.

## HD font and HD UI atlas

Every preparation adds `font_coverage.zip`: the shipped `ltn16.qbf` paired with
the ROM's own font (64x64 coverage cells, density 4, native metrics).

With the HD UI texture pack prepared, Forge also installs its atlas as
`ui_atlas_hd.png`, passed to the game with `--topscreen-ui-atlas-hd`; it applies
to the exact native atlas bytes, and a user texture pack that replaces the
atlas wins. Without the pack the game uses the native atlas resolution.

## Ownership and files

- `tools/triaevum_release/topscreen_assets.py`: verifies the shipped assets,
  builds the O3TU pack, installs the animations and the HD font coverage, and
  the HD UI atlas from the prepared texture pack; content-addressed cache with
  atomic writes.
- `tools/triaevum_release/ui_texture_pack.py`: the HD UI texture pack (its
  download URL, catalogue and verified extraction); its archive contract,
  `vanilla_ui_hud_3_2_archive`, is in `supported_revisions.json`.
- `tools/oot3d/decomp_support/scripts/build_topscreen_texture_override_pack.py`:
  `build_texture_pack(singlescreen_ui_atlas=...)` and O3TUv2 output.
- `precompiled_titles.py` prepares the pack before transactional activation;
  `forge.py` writes the launch arguments and the runtime receipt.
- Runtime consumers: `tools/oot3d/ui_topscreen/oot3d_top_screen_texture_overrides.*`,
  `tools/oot3d/native_game_runtime/oot3d_native_ui_texture_provider.*`. The
  Items hint (SELECT ?), the D-pad cycle marks, the HUD button circles, the
  D-pad cross, the ZR/ZL labels and the Ocarina page arrows draw from the
  shipped custom_ui01 atlas; nothing reads the retired 2.1.1 menu atlas or
  2.1.1's replaced menu_top_parts00.

Private outputs live in `data/mods/topscreen/<source-key>/`:
`atlas_overrides.o3tu`, `zelda_link_ext.zar`, `import.json`,
`font_coverage.zip`, `fonts_import.json`, and with the HD UI texture pack
`ui_atlas_hd.png`.
