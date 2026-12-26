# Hourwood

<p align="center">
  <img src="docs/images/hourwood-emblem.png" width="260" alt="Hourwood's emblem: a small winged light between two curved trees">
</p>

Hourwood runs your own copy of *Ocarina of Time 3D* natively on a Windows PC,
on one screen, with a new interface, a free camera and modern controls.

It is a modified version of **[TriAevum](https://github.com/coccofresco/TriAevum)**
by **coccofresco** and its contributors. The recompiled engine, the renderer and
most of what makes the game run are their work. Hourwood is a separate project:
please don't report its problems to them.

No game, ROM or game asset is included or downloaded. You need your own
decrypted copy (`.3ds` or `.cci`), European or American version.

## What Hourwood changes

Changed since TriAevum v0.8.0-beta.2, from December 2026 on:

- **A new interface**: pause menu with tabs, ordered items and 3D previews, a
  sharp full-screen map and minimap, new dialogue boxes and answers, ocarina
  notes on screen, new button pictures and letters, all in one style of torn
  paper, dark wood and gold.
- **Controls**: a camera you can move, a jump button, a roll button, sprint, one
  quick item with its own choices, and a menu that shows them on a controller.
- **Cutscenes** can be skipped, with a second press to confirm.
- **Fixes**: less stutter and fewer freezes when an area loads, no ghosting in
  motion, a camera that stays inside the room, night grass at the right brightness.
- **A new launcher** in the same style, with plainer words.
- **Left out**: the MXAO ambient occlusion and the SingleScreen files. Their
  authors gave them to TriAevum only. The shadows now use AMD's CACAO, and the
  button pictures and letters are drawn for Hourwood.

<img src="docs/images/hourfall-emblem.png" width="72" align="right" alt="Hourfall">

**Hourfall** is the same for *Majora's Mask 3D*, made from TriAevum's Moonfall
Curse: one item button, a mask button, the same menus and the same launcher. It
is built from this repository too, and needs the European game. It is newer than
Hourwood and less tested.

## Install

1. Unpack the Windows ZIP into a folder of its own. Keep the path short.
2. Start `HourwoodLauncher.exe` and choose your game file.
3. Press **Play**, or start `Hourwood.exe` later.

The [user guide](docs/USER_GUIDE.md) has the details. Hourwood is tested on
Windows 11 with an AMD card. The Linux and Android parts come from TriAevum and
have not been tried with these changes.

Hourwood does not take TriAevum's update packages, and TriAevum does not take
Hourwood's. Saves, backups and settings from TriAevum v0.8.0-beta.2 can be used.

## Thanks

- **coccofresco** and [TriAevum's contributors](docs/TRIAEVUM_CONTRIBUTIONS.md), for the project all of this stands on.
- **M-1 (rlgcarrot)**, whose [SingleScreen](https://gamebanana.com/mods/695893) showed how this game works on one screen. You can [buy M-1 a coffee](https://ko-fi.com/rlgcarrot).
- **chubbycubby**, for [OoT3D Vanilla UI/HUD](https://gamebanana.com/mods/701929), which the launcher can download for you, and **OTPR26**, for [Ocarina Reframed](https://github.com/OTPR26/OOT3DHud).
- **HugAMuffin**, for the optional [Vanilla+ Link Remodel](https://gamebanana.com/mods/705890).
- **Azahar, Ship of Harkinian, libultraship, NVIDIA NRI**, SDL and its controller list.
- **Juan Pablo del Peral**, for the Alegreya Sans typeface.
- **Nintendo and Grezzo**, who made the game.

[All credits and licences](THIRD_PARTY_NOTICES.md)

## Source and licence

Hourwood is free software under the **GPL-3.0-or-later**, like TriAevum. Other
parts keep their own licences: see [licence scope](LICENSE_SCOPE.md),
[third-party notices](THIRD_PARTY_NOTICES.md) and the [source offer](SOURCE_OFFER.md).
TriAevum's own front page is kept in [docs/TRIAEVUM_README.md](docs/TRIAEVUM_README.md).
Like TriAevum, Hourwood is made with the help of AI, under human direction.

Hourwood is an independent fan project. It is not affiliated with or endorsed
by Nintendo or by TriAevum.
