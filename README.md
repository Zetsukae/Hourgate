# Hourgate

<p align="center">
  <img src="docs/images/hourgate-emblem.png" width="260" alt="Hourgate's emblem: a sword in its stone between two curved blue trees">
</p>

Hourgate plays your own copies of *Ocarina of Time 3D* and *Majora's Mask 3D*
natively on a Windows PC. You choose the game in one window; Hourgate prepares it
from your game file and starts it.

No game, ROM or game asset is included or downloaded. You need your own
decrypted copies (`.3ds` or `.cci`).

## The two games

<img src="docs/images/hourwood-emblem.png" width="130" align="left" alt="Hourwood's emblem: a blue fairy between two green trees">

### Hourwood

*Ocarina of Time 3D* on one screen, with a new interface, a free camera and
modern controls. Needs the European or American version.

<br clear="left">

<img src="docs/images/hourfall-emblem.png" width="130" align="left" alt="Hourfall's emblem: a dark fairy between two violet trees">

### Hourfall

*Majora's Mask 3D* with the same menus and controls, one item button and a mask
button. Needs the European version. It is newer than Hourwood and less tested.

<br clear="left">

## Made from TriAevum

This is a modified version of **[TriAevum](https://github.com/coccofresco/TriAevum)**
by **coccofresco** and its contributors. The recompiled engine, the renderer and
most of what makes the games run are their work; Hourfall comes from their
Moonfall Curse. Hourgate is a separate project: please don't report its problems
to them.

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
- **One launcher** for both games, in the same style and with plainer words.
- **Left out**: the MXAO ambient occlusion and the SingleScreen files. Their
  authors gave them to TriAevum only. The shadows now use AMD's CACAO, and the
  button pictures and letters are drawn for this project.

## Install

1. Unpack the game's Windows ZIP into a folder of its own. Keep the path short.
2. Start `Hourgate.exe` and choose your game file.
3. Press **Play**.

With both games, put their folders side by side and a copy of `Hourgate.exe`
next to them. It then shows both and opens the one you chose last.

The [user guide](docs/USER_GUIDE.md) has the details. The games are tested on
Windows 11 with an AMD card. The Linux and Android parts come from TriAevum and
have not been tried with these changes.

Hourgate does not take TriAevum's update packages, and TriAevum does not take
Hourgate's. In Hourwood, saves, backups and settings from TriAevum v0.8.0-beta.2
can be used.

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

Hourgate, Hourwood and Hourfall are free software under the **GPL-3.0-or-later**, like TriAevum. Other
parts keep their own licences: see [licence scope](LICENSE_SCOPE.md),
[third-party notices](THIRD_PARTY_NOTICES.md) and the [source offer](SOURCE_OFFER.md).
TriAevum's own front page is kept in [docs/TRIAEVUM_README.md](docs/TRIAEVUM_README.md).
Like TriAevum, they are made with the help of AI, under human direction.

This is an independent fan project. It is not affiliated with or endorsed
by Nintendo or by TriAevum.
