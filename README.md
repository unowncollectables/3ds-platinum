<p align="center">
  <img src="assets/banner.svg" alt="Platinum 3DS, New 3DS Edition" width="860">
</p>

<h1 align="center">Pokémon Platinum for New 3DS</h1>

<p align="center">
  Sinnoh in widescreen, with stereoscopic 3D, a GPU-drawn picture, following Pokémon, and an in-game settings app.
</p>

<p align="center">
  <a href="#setup"><img alt="New 3DS / New 2DS XL" src="https://img.shields.io/badge/New_3DS_%2F_New_2DS_XL-1e345b?style=flat-square"></a>
  &nbsp;
  <a href="LICENSE"><img alt="License: GPL v3" src="https://img.shields.io/badge/license_GPL_v3-4e679c?style=flat-square"></a>
  &nbsp;
  <a href="#status"><img alt="Status: in active development" src="https://img.shields.io/badge/status%3A_in_active_development-8a6232?style=flat-square"></a>
  &nbsp;
  <a href="#status"><img alt="December 2026 work: not yet on hardware" src="https://img.shields.io/badge/December_2026_work-not_yet_on_hardware-8a6232?style=flat-square"></a>
  &nbsp;
  <a href="#settings"><img alt="Wide View + stereo 3D" src="https://img.shields.io/badge/Wide_View_%2B_stereo_3D-3d5a80?style=flat-square"></a>
  &nbsp;
  <a href="https://discord.gg/VbCzqKkJcU"><img alt="Join the Discord" src="https://img.shields.io/badge/Discord-Unown_Collectables-5865f2?style=flat-square"></a>
</p>

<p align="center">
  <a href="https://github.com/unowncollectables/patch-builder/releases/latest"><strong>Download the Windows builder</strong></a>
  &nbsp;·&nbsp;
  <a href="#setup"><strong>Setup guide</strong></a>
  &nbsp;·&nbsp;
  <a href="#2-build-your-copy"><strong>Build instructions</strong></a>
  &nbsp;·&nbsp;
  <a href="#settings"><strong>Settings</strong></a>
  &nbsp;·&nbsp;
  <a href="https://discord.gg/VbCzqKkJcU"><strong>Join the Discord</strong></a>
</p>

> [!IMPORTANT]
> **Not everything on main has been played on a 3DS.** The November 2026 SoulSilver sync has had hardware runs from
> testers, and their reports became fixes (settings app, game font, Black 2 sprites). The **December 2026 work has not**:
> the second sync (native wide, bottom size, 60 fps battles, town life, DexNav, daily tasks, the doubles type hint), the
> whole-port bug sweep, and the naming keyboard fix were checked with syntax checks, patch checks, and host tests. As of
> 21 December 2026, main (`9cbdf4a`) also builds to a `.3dsx` and boots and plays in the Azahar emulator, but it has not
> been run on real hardware. The **third sync of 29 December** (settings menu, 3D look, Weather look, Wild mix, Battle area and more) has
> only been compiled and linked. Keep a copy of your save off the SD card before trying a build from current main.

## Contents

<table>
  <tr>
    <td width="33%"><a href="#features">Features</a></td>
    <td width="33%"><a href="#about">About</a> · <a href="#see-it-in-play">See it in play</a></td>
    <td width="33%"><a href="#new-from-soulsilver">New from SoulSilver</a></td>
  </tr>
  <tr>
    <td><a href="#setup">Setup</a></td>
    <td><a href="#settings">Settings</a></td>
    <td><a href="#black-2-battle-sprites-optional">Black 2 sprites</a> · <a href="#gba-slot-and-pal-park-optional">GBA slot</a></td>
  </tr>
  <tr>
    <td><a href="#wireless--online">Wireless &amp; online</a></td>
    <td><a href="#status">Status</a></td>
    <td><a href="#for-developers">For developers</a></td>
  </tr>
</table>

[Troubleshooting](#troubleshooting) · [Credits](#credits) · [Legal](#legal)

---

## Features

**Sinnoh on the 3DS's own hardware.** Platinum is compiled to run natively on the New 3DS. The 3DS GPU draws the 3D
world and most of the 2D picture, so there is room for widescreen, stereo depth, and extras the DS never had.

| | |
| --- | --- |
| **Wide View** | More of the overworld at the sides, plus wide battle and menu layouts across the full 400-pixel top screen. With the 3D slider up, the wide battle and menu layouts are drawn on the GPU for both eyes. An experimental **Native wide** mode (off by default) shows the overworld at 400×240 at 1:1. |
| **Stereoscopic 3D** | Depth from the 3D slider in the field and in battles, with adjustable strength and a choice of battle depth styles (Gentle, Strong, Foe Deeper). |
| **GPU picture** | The GPU draws the 3D layer and composes both screens. SoulSilver's tuned speed setup (3D worker thread, in-between overworld frames, GPU fades) is the default. |
| **Following Pokémon** | Your lead (or any party slot) walks behind you, HGSS style, and can talk, cry, find items, and pop out of its ball. Needs a `followers.bin` made from your own SoulSilver dump. |
| **Settings app** | <kbd>L</kbd> + <kbd>R</kbd> + <kbd>Y</kbd> opens a touch settings app with help text for every row, in SoulSilver's design. Everything is saved to `config.txt`, never to the save. |
| **Hunting tools** | Encounter counter, shiny hunt suite, shiny odds, visible shiny sparkle, "Wild Pokémon here" for the current map, a battle Y screen with catch odds, and an optional DexNav search with a chain. |
| **Seasons and weather** | Showers and winter snow in clear towns and routes, and tree leaves that follow the season. Only the picture changes; battles and scripts see the game's own weather. |
| **Quality of life** | Fast and auto-advance text, Repel prompt, IV/EV view on the summary, reusable TMs, HMs without learning, whole-party Exp. Share, auto-run, swap a catch into the party, touch quick menu and bottom icon menu. |
| **Daily life** | Optional town life (Poké Marts close at night, festivals, a partner with moods) and daily and weekly tasks that pay items into your bag. |
| **Distortion World** | Optional depth, drifting debris, camera roll, and an uneasy partner on the way to Giratina. |
| **Saves** | Your save stays a normal 512 KiB Platinum save. The port keeps a validated chain of up to eight backups and can export a checked copy from Settings. |
| **Wireless** | Union Room and Pokémon Center trades between two consoles running the port, over 3DS local wireless. Online GTS is in progress. |
| **HOME Menu** | An optional `.cia` with an animated 3D banner, alongside the Homebrew Launcher `.3dsx`. |

Brought over from the SoulSilver port in November and December 2026. Rows marked *on* start on, as in SoulSilver; the
rest start **off**. Details and the switch for each are under [New from SoulSilver](#new-from-soulsilver).

- **A battle companion** *(on)*. Press <kbd>Y</kbd> in battle for an overlay with wild info and catch odds, or the trainer's team, moves, PP, ability, and item, plus a rough damage and speed check. In doubles, the target buttons show how effective your move is. The battle keeps running.
- **Hunt stats on ZR** *(on)*. <kbd>ZR</kbd> in the field opens the hunt stats as an overlay.
- **Sharp game text** *(on)*. Every game text window, on both screens, drawn at the 3DS's own resolution instead of the stretched DS picture.
- **Livelier visible wild Pokémon** *(on)*. They pace, look around, come over to you, step aside for NPCs, and call out. More behaviours came in December: some charge or back off, parents return for young ones, Abra teleports, ghosts drift by.
- **Seasons, weather, and event Pokémon without the event** *(on)*.
- **Mobile PC**. A **Boxes** tile in the Quick menu opens the PC boxes from the field.
- **Animated Black 2 sprites**. The Black 2 / White 2 sprites in battle and in every other Pokémon picture, from a pack made out of your own Black 2 dump.
- **A virtual GBA slot**. Migrate from a GBA game and Pal Park, read from your own GBA dump and a copy of its save.
- **Native wide, Bottom size, and 60 fps battles** *(December)*.
- **Town life, DexNav, and Daily tasks** *(December, on)*.
- **3D look, Weather look, and Wild mix** *(December)*. New overworld depth for the 3D slider, a soft rainbow and seasonal petals, leaves and snow, and optional Kanto, Johto and Hoenn Pokémon in the wild.
- **Battle area** *(December, experimental, off)*. Battles in front of the real place you are standing in, as a picture or as a live 3D scene.

## About

**Pokémon Platinum for New 3DS** is a fan-made, native New Nintendo 3DS port of Pokémon Platinum (US, Rev 1). It is
built on [pspoke](https://github.com/IbrahimIrfan/pspoke) and the [pret/pokeplatinum](https://github.com/pret/pokeplatinum)
decompilation, retargeted from the PSP to the 3DS with devkitARM, with melonDS's renderer for the 2D engines. It is not a
DS emulator and not a ROM hack: the game is compiled for the 3DS and launched from the Homebrew Launcher, or installed as
a `.cia` on the HOME Menu, on a New 3DS, New 3DS XL, or New 2DS XL with custom firmware (Luma3DS). It needs the New 3DS's
extra memory and CPU cores.

It is the sister of the [HeartGold &amp; SoulSilver New 3DS port](https://github.com/unowncollectables/Pokemon-HeartGold-SoulSilver-New3ds).
The two share one platform layer: it started here, SoulSilver forked it in October 2026, and syncs in November and
December 2026 brought SoulSilver's version back (see [For developers](#for-developers)).

> [!NOTE]
> **Independent project.** This port was made separately from, and independently of,
> [GabeSud0/pokeplatinum-3ds](https://github.com/GabeSud0/pokeplatinum-3ds). It is a different codebase. A few
> lower-menu and layout ideas were borrowed later (see [Credits](#credits)).

This repository holds source code, patches, tooling, and documentation. It contains no ROMs, keys, extracted game data,
saves, or prebuilt builds. You build your own copy from a legally dumped Platinum cartridge you own. Please do not ask
for ROMs or builds.

## See it in play

### Wide View, following Pokémon, and the Settings app

<table>
  <tr>
    <td align="center" width="50%" valign="top">
      <img src="assets/screens/sunyshore-wide.png" alt="Sunyshore City in Wide View with Tropius following, ambient rain, and the Pokétch quick-menu strip below" width="400"><br>
      <sub>Sunyshore City in Wide View with Tropius following, ambient rain, and the Pokétch plus quick-menu strip below.</sub>
    </td>
    <td align="center" width="50%" valign="top">
      <img src="assets/screens/battle-wide.png" alt="Sunset wild battle in Wide View with sharp game text and the touch-screen command menu below" width="400"><br>
      <sub>Sunset wild battle in Wide View with sharp game text and the full touch-screen command menu below.</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%" valign="top">
      <img src="assets/screens/settings.png" alt="The in-game Settings app on the Battle tab with all six tabs and top-screen help box" width="400"><br>
      <sub>In-game Settings app (<strong>L + R + Y</strong>) on the Battle tab, with all six tabs (Look, Battle, Play, Pals, System, Debug) and the top-screen help box.</sub>
    </td>
    <td align="center" width="50%" valign="top">
      <img src="assets/screens/bag-wide.png" alt="Bag screen Items pocket in Wide View with sharp game text and touch-screen pocket wheel below" width="400"><br>
      <sub>Bag screen (Items pocket) in Wide View with sharp game text and the touch-screen pocket wheel below.</sub>
    </td>
  </tr>
</table>

<details>
<summary><strong>More scenic shots</strong> — Spear Pillar &amp; Route 210 in the rain</summary>

<table>
  <tr>
    <td align="center" width="50%" valign="top">
      <img src="assets/screens/spear-pillar.png" alt="Spear Pillar atop Mt. Coronet with Girafarig following and the Pokétch quick-menu strip below" width="400"><br>
      <sub>Spear Pillar atop Mt. Coronet with Girafarig following and the Pokétch quick-menu strip below.</sub>
    </td>
    <td align="center" width="50%" valign="top">
      <img src="assets/screens/route210-rain.png" alt="Route 210 in the rain in Wide View with seasonal trees, Girafarig following, and the Pokétch Berry Map below" width="400"><br>
      <sub>Route 210 in the rain in Wide View with seasonal trees, Girafarig following, and the Pokétch Berry Map below.</sub>
    </td>
  </tr>
</table>

</details>

<sub>Captured 21 December 2026 in standard Azahar 2127.1.1 from a fresh build of <code>main</code> (<code>9cbdf4a</code>) using disposable test-save copies with the FPS counter off. Paired native 3DS screens (400×240 top, 320×240 bottom), no touch-ups. <a href="assets/screens/README.md">Capture notes</a>.</sub>

## New from SoulSilver

Each feature below is a port of a SoulSilver feature onto Platinum's own code, with a settings row to switch it. Rows
that start **on** follow SoulSilver's defaults; the rest start **off**. None of them writes to the save except through
the game's own calls (daily task rewards go into the bag, and DexNav's boosted wild Pokémon are made by the game's own
code). The November features were compiled and linked, then reached testers, who sent back fixes. The December features
(native wide, bottom size, 60 fps battles, town life, DexNav, daily tasks, the doubles hint) were checked with syntax
checks, patch checks, and host tests only and have **not been built or played**. The full mapping, hook by hook, is in
[`docs/SOULSILVER_SYNC.md`](docs/SOULSILVER_SYNC.md).

### Battle Y screen and damage check

| Settings row | Key | Tab |
| --- | --- | --- |
| Battle Y screen | `catch_overlay` | Debug |
| Damage check | `dmg_check` | Debug |
| Move type hint | `type_hint` | Debug |

With **Battle Y screen** on (the default), <kbd>Y</kbd> in battle opens SoulSilver's battle screen as an overlay while the
battle keeps running. In a wild battle it shows the Pokémon's info, catch odds, and a hunt page; in a trainer battle it shows the
foe's moves, PP, ability, and item, and its team's HP. **Damage check** adds a rough damage and speed page (singles
only). **Move type hint** shows SUPER and RESIST on the move buttons, and, since December, on the target buttons in
doubles. The lower menu and bottom strip hide while the overlay is up, and <kbd>Y</kbd> in battle no longer opens the
settings app.

### Hunt stats on ZR

| Settings row | Key | Tab |
| --- | --- | --- |
| Hunt stats (ZR) | `hunt_stats` | Battle |

<kbd>ZR</kbd> in the field opens the hunt stats overlay. It needs **Encounter counter** (`hunt_counter`) on, which is the
default. If you turned on **ZR = item (Y)** on the System tab, turn it off, because it takes the <kbd>ZR</kbd> button. The numbers live in
`hunt.txt`, next to `config.txt`, never in the save.

### Sharp game text

| Settings row | Key | Tab |
| --- | --- | --- |
| Sharp game text | `sharp_game_text` | Debug |

Every game text window on both screens is drawn at the 3DS's resolution. It needs a scale mode (**1.25X** or **FILL**)
and applies to text already on screen when you toggle it. It starts **on**, as in SoulSilver. Since December, the naming
screen's keyboard letters are placed key by key, so each letter sits on its own key. If text goes missing or looks
doubled, turn it off.

### Mobile PC

| Settings row | Key | Tab |
| --- | --- | --- |
| Mobile PC | `mobile_pc` | System |

With it on, the Quick menu gets a **Boxes** tile as soon as you have a Pokémon (no Hall of Fame needed). It fades out, opens the game's own PC box app
(Move Pokémon, as at a Pokémon Center PC), and brings you back to the field. It is not offered in the Mystery Zone,
Great Marsh, Pal Park, or Distortion World. Platinum has no SoulSilver party-screen
chip, so the Quick menu tile replaces it, and SoulSilver's one-time unlock fanfare is not ported.

### Black 2 sprites

| Settings row | Key | Tab |
| --- | --- | --- |
| Black 2 sprites | `b2_sprites` | Battle |

See [Black 2 battle sprites](#black-2-battle-sprites-optional) below.

### Wide on GPU

| Settings row | Key | Tab | Starts as |
| --- | --- | --- | --- |
| Wide on GPU | `wide_gpu` | Debug | **SLIDER UP** (on whenever the 3D slider is up) |

Platinum's own GPU wide layout for battles and menus was dropped in the first half of the sync and is back, now on
SoulSilver's compositor. With the 3D slider up, wide battle and menu frames are drawn on the GPU for both eyes. Wide
frames always wait for their own draw (no in-between frame or overlap), rotated or scaled sprites send the frame to the
CPU wide path, and Foe Deeper's per-row shift is not applied on wide frames. **ALWAYS** also uses it with the slider
down; **OFF** uses the CPU wide path. It starts on because it restores Platinum's behaviour from before the sync.

### GBA slot and Pal Park

| Settings row | Key | Tab |
| --- | --- | --- |
| GBA slot | `slot2` | System |
| GBA pak | `slot2_pak` | System |

See [GBA slot and Pal Park](#gba-slot-and-pal-park-optional) below.

### Livelier visible wild Pokémon

| Settings row | Key | Tab |
| --- | --- | --- |
| Visible wild Pokémon | `wild_vis` | Debug |
| Wild Pokémon behave | `wild_vis_alive` | Debug |
| Wild Pokémon call | `wild_vis_cries` | Debug |

Platinum keeps its own visible wild Pokémon (`wild_vis`, grass only, drawn by the port) and gains the parts of
SoulSilver's that fit it. Whenever **Visible wild Pokémon** is on, they no longer walk onto people or each other, step
aside or slip away when an NPC walks onto them, and spawn from the clock, so they differ after a Continue. With **Wild
Pokémon behave**, each one gets a pace (calm, lazy, or lively), looks around, curious ones come over and stop beside you
when you stand still, lively ones step away as you approach, and they go home when the time of day changes. With **Wild
Pokémon call**, those within seven tiles call now and then, panned and quieter with distance.

The December sync added more to **Wild Pokémon behave**: some charge a weaker lead and back off from a stronger one, one
of a kind you have with you tags along, parents come back for young ones, Abra teleports, Ditto drops its disguise,
Hoothoot hoots on the hour, ghosts drift by at night, swarm species parade, and there are shooting stars and rainbows.
These change pictures and sounds only; the battle is the one the game would give for that species. There are no visible
wilds during the Great Marsh Safari Game or with a partner.

Not ported: herds and families, alarm calls, rain species and splashes, chases, cave fly-bys, surf and shore wilds, the
Safari Zone, and scattering after a battle (Platinum's visible wilds all leave when a battle starts).

### Seasons, weather, and event Pokémon

| Settings row | Key | Tab | Starts as |
| --- | --- | --- | --- |
| Ambient weather | `ambient_weather` | Look | ON |
| Seasonal trees | `seasonal_trees` | Look | ON |
| Event Pokémon w/o event | `event_any_mon` | Play | ON |

**Ambient weather** gives outdoor towns and routes that have clear weather showers (snow in winter, more often on Route
210 north, Route 211 east, and Celestic Town), rolled once per area and three-hour window. **Seasonal trees** tints the
leaves of the game's trees by the weekly season when an area loads. Only the picture changes: the saved weather is never
written, so battles and scripts see the game's own weather. **Event Pokémon w/o event** counts the Member Card, Oak's
Letter, Azure Flute, and Secret Key as in the bag, and the Darkrai, Shaymin, Arceus, and Rotom distributions as
received, so those scenes can play without the event. Nothing is added to your bag.

### Native wide, bottom size, and 60 fps battles

| Settings row | Key | Tab | Starts as |
| --- | --- | --- | --- |
| Native wide | `native_wide` | Look | OFF |
| Bottom size | `bottom_1x` | Look | FULL |
| 60 fps battles | `fps60_battle` | Battle | OFF |

*New in December 2026, not yet built or played.* **Native wide** (experimental, needs Wide view on) shows the 400×240
overworld at 1:1 (**FIELD**), or also battles, menus, and movies at 1:1 with edge colours filling the sides (**ALL**).
Some effects stop at the DS edges. **Bottom size** can centre the DS touch screen at its own 256×192 pixels (**1:1**)
instead of filling the 320×240 screen; taps in the margins are ignored. **60 fps battles** uses the same in-between 3D
pictures as the 60 fps overworld while a battle runs. The 3D slider also has a small dead zone now, so it stays flat at
its lowest notch.

### Town life, DexNav, and Daily tasks

| Settings row | Key | Tab | Starts as |
| --- | --- | --- | --- |
| Town life | `town_life` | Pals | ON |
| DexNav search | `dexnav` | Battle | ON |
| Daily tasks | `daily_tasks` | Play | ON |

*New in December 2026, not yet built or played.* **Town life** can close Poké Mart doors from 10 PM to 4 AM (you just
don't walk in), give the following Pokémon moods by weather, season, and place, and add holiday festivals with
confetti or fireworks. **DexNav search** (needs **Visible wild Pokémon**) lets you tap a Pokémon on the "Wild Pokémon
here" page to search for it: the next visible wild that steps out is that species, and winning or catching it raises a
chain with extra shiny rolls, perfect IVs, egg moves, and held items. Run or cycle up to it and it flees. **Daily
tasks** give three goals a day and two a week that follow your badges (walk, battle, catch, fish, plant berries, hatch
eggs), shown on a Task list page, and pay an item into the bag. Chains and tasks are kept in `dexnav.txt` and
`tasks.txt`, never in the save.

### Also from SoulSilver

Move type hint, GTS server picker, achievement toasts, the ribbon checklist, celebrations, and the roamer and Day-Care
tracker are fed from Platinum's own game data and start on, as in SoulSilver. The tracker is on the **Battle** tab as
**Tracker** (with a "Roamers & Day Care" page); the GTS picker is on the **System** tab.

### Renderer speed-ups

Always on, with no setting. Two of SoulSilver's renderer patches: sprites are bucketed by priority in one pass per
scanline, and the display-list cache probes a packed key array. The picture is the same; the CPU does less work. The
speed gain has been measured in SoulSilver's profile, not on Platinum.

### Not ported

SoulSilver's Pokégear encounter finder and its slot chances are Johto map screens. Platinum's settings **Wild Pokémon
here** page already lists the current map's species with level ranges and chances per method, and the game's own Pokédex
area map covers the rest.

## Setup

Build from your own US Platinum dump. The repository has no ROM in it. If you already play this port, copy your save off
the SD card before replacing the build.

### 1. Check your kit

| You need | |
| --- | --- |
| Console | New Nintendo 3DS, New 3DS XL, or New 2DS XL with custom firmware (Luma3DS) and the Homebrew Launcher. FBI for the `.cia`. See the [3DS Hacks Guide](https://3ds.hacks.guide/). |
| Game | Your own dump of Pokémon Platinum (US, Rev 1), SHA-1 `0862ec35b24de5c7e2dcb88c9eea0873110d755c`. Rev 0, other regions, trimmed or patched files will not work. |
| Optional | Your own Pokémon SoulSilver (US) dump for following Pokémon, your own Black 2 (US) dump for animated sprites, your own GBA dump and save for the GBA slot. |
| PC | About 10 GB of free disk. The first build takes an hour or more. |

### 2. Build your copy

On **Windows 10/11**, download **Pokemon3DSBuilder.exe** from the
[patch-builder releases](https://github.com/unowncollectables/patch-builder/releases/latest) and choose your Platinum
`.nds`. It installs the tools, checks the dump, builds, and can copy everything to the SD card, backing up your save
first. See the [patch-builder README](https://github.com/unowncollectables/patch-builder) for details.

> [!WARNING]
> **Windows SmartScreen:** if Windows says "Windows protected your PC", press **More info**, then **Run anyway**. This
> is normal for a new, unsigned download.

<details>
<summary><strong>Build by hand on Linux or WSL2</strong></summary>

Install [devkitPro](https://devkitpro.org/wiki/Getting_Started) (`sudo dkp-pacman -S 3ds-dev`), Python 3 with
`ndspy` and `pillow`, Git, make, and patch. Keep the ROM outside the clone.

```sh
git clone https://github.com/unowncollectables/3ds-platinum.git ~/3ds-platinum
git clone https://github.com/unowncollectables/patch-builder.git ~/patch-builder
cd ~/patch-builder
sudo P3DS_ROOT=~/3ds-platinum bash p3ds_build.sh setup   # once
P3DS_ROOT=~/3ds-platinum P3DS_PLATINUM=/path/to/platinum.nds bash p3ds_build.sh all
```

That prepares pspoke with `pspoke-patches/`, runs `scripts/rebuild_all.sh`, applies `work_patches/`, then runs `make`
in `platinum3ds/full` (output: `platinum3ds_full.3dsx`). Run `make cia` there for the HOME Menu version.
`bash p3ds_build.sh check` lists anything missing.

</details>

### 3. Launch on the console

Put your dump at `sdmc:/3ds/platinum3ds/platinum.nds`.

| Launch | Where the program goes |
| --- | --- |
| Homebrew Launcher | Copy `platinum3ds_full.3dsx` into `sdmc:/3ds/platinum3ds/`. |
| HOME Menu | Copy `platinum3ds.cia` to `sdmc:/cias/` and install it with FBI. It uses the same folder, save, and settings as the `.3dsx`. |

<details>
<summary><strong>Save files and SD card layout</strong></summary>

Platinum uses these files in `sdmc:/3ds/platinum3ds/`.

| File | Role |
| --- | --- |
| `platinum.nds` | Your US Rev 1 cartridge dump. The game only reads it. |
| `platinum.sav` | The 512 KiB save, a normal Platinum save. |
| `platinum.sav.bak1` … `.bak8` | Validated rotating backups, made at launch, about 2 seconds after each in-game save, and at exit. |
| `export/` | Checked copies made by **Export save** in Settings. |
| `config.txt` | Settings. Delete a line to return that key to its built-in default. |
| `hunt.txt` | Encounter and hunt counters. Separate from the save. |
| `followers.bin` | Following Pokémon sprites, made from your own SoulSilver dump. Optional. |
| `b2sprites.bin` | Black 2 sprite pack, made from your own Black 2 dump. Optional. |
| `slot2/`, `slot2-work/` | Your GBA dumps and saves, and the working copies the game writes. Optional. |
| `prefetch.bin` | What zone prefetch has learned. Safe to delete. |
| `log.txt` | The current run log. `log_crash.txt` keeps the log from an unclean exit, `log_prev.txt` the last clean one. |

To bring in a cart, flashcart, or emulator save, copy it over `platinum.sav` (keep a copy of the old one first). There
is no import step.

</details>

## Black 2 battle sprites (optional)

The port can swap the Pokémon sprites for the animated ones from Black 2 / White 2. It is off by default.

1. Make the sprite pack from your own US Black 2 dump with the builder's **Black 2 sprites** step (SoulSilver's
   `tools/b2sprites/build_pack.sh`). This repository contains none of Black 2's art.
2. Put the pack at `sdmc:/3ds/platinum3ds/b2sprites.bin`. If that folder has none, the game uses
   `sdmc:/3ds/soulsilver3ds/b2sprites.bin`, so one pack can serve both ports.
3. In the game, open Settings (<kbd>L</kbd> + <kbd>R</kbd> + <kbd>Y</kbd>) → Look → **Black 2 sprites**.

In battle the sprites are full size, move more slowly at yellow or red HP, and hold still while asleep or frozen. Every
other Pokémon picture uses them too, fitted into the game's 80×80 box. The pack is read once per battle; without it, the
game's own sprites are used. The DP-style pictures that a few screens ask for keep the game's art. Testers have run
it on hardware, and their reports led to fixes in November and December 2026 (back sprite size, flicker, stat-boost
effects).

## GBA slot and Pal Park (optional)

A virtual GBA game pak in the DS's GBA slot, as on a DS Lite, so the game's own **Migrate from** and Pal Park work. It is
off by default.

1. Put your own GBA ROM dump and its save in `sdmc:/3ds/platinum3ds/slot2/` as `<name>.gba` and `<name>.sav`.
2. In Settings → Play, turn on **GBA slot**. **GBA pak** picks which `.gba` is in the slot (1 = first by name).
3. Restart or soft reset: the main menu checks the slot at start.

The first time, the save is copied to `slot2-work/<name>.sav`, and the game only ever reads and writes that copy. Your
original `.sav` is never written. **Migrate from** appears on the main menu once you have the National Pokédex and the
GBA game is the same language. A pak in the slot also turns on Platinum's own GBA-slot wild Pokémon, as a real pak does.
SoulSilver's continue-menu GBA SLOT button is not ported; the pak is chosen in Settings instead. Not yet tried in an
emulator or on hardware.

## Settings

Open Settings with <kbd>L</kbd> + <kbd>R</kbd> + <kbd>Y</kbd>, or touch and hold the top-left corner of the bottom
screen in the field. The game pauses while it is open.

| | |
| --- | --- |
| Browse | <kbd>L</kbd> and <kbd>R</kbd>, or tap a tab. Up and down choose a row; the top screen shows its help line. |
| Change | <kbd>←</kbd> <kbd>→</kbd> or <kbd>A</kbd>, or tap the row. |
| Debug tab | Press <kbd>SELECT</kbd> inside the app to show or hide it. |
| Apply and save | Close with <kbd>B</kbd>, <kbd>START</kbd>, or <kbd>L</kbd> + <kbd>R</kbd> + <kbd>Y</kbd>. Changes are written to `config.txt`. |

**Updating from an older build?** A line already in `config.txt` wins over a new default, so your existing settings
carry over as they are. To start from the current defaults, close the game, keep a copy of `config.txt`, remove it from
the folder, and relaunch. This resets settings only; leave your `.sav` in place.

<details>
<summary><strong>Tabs and rows</strong></summary>

Six tabs, in SoulSilver's layout. **Debug** is hidden until you press <kbd>SELECT</kbd> in the app.

| Tab | Rows |
| --- | --- |
| Look | Native wide, Bottom size, Camera zoom, Ambient weather, Weather look, Seasonal trees, 3D strength, 3D look, Battle 3D depth, Time-of-day tint, Distortion 3D depth, Distortion debris, Distortion camera roll, Uneasy Pokémon, Distant cry |
| Battle | Faster battles, SELECT = reset, Skip intro on reset, Shiny odds, Hunt stats (ZR), Only visible battle, 60 fps battles, Battle menu on GPU, DexNav search, Black 2 sprites, Hunt stats page, Wild Pokémon here, Roamers & Day Care, Swap catch into party, Exp. Share: party |
| Play | Reusable TMs, Field moves w/o HM, Repel prompt, No wild battles, Event Pokémon w/o event, Ribbon checklist (X), Achievement toasts, Fast text, Hold B skips text, Auto-advance text, Daily tasks, Task list, Wild mix, Global Terminal, Hidden item ping, Infinite money, Always catch, Shiny wild, Fast eggs, EXP boost, Rare Candy 99, Infinite PP, Fast running (B), Walls: hold R, Time of day |
| Pals | Town life, Following Pokémon, Follower slot, Follower talk, Follower cry, Finds items, Emote bubbles, Ball pop-out, Area talk, Friendship talk, Idle look-around, Follower gap, Behind player |
| System | Bottom icon menu, Auto run, Export save, Mobile PC, GBA SLOT, GBA pak, Quick menu, Touch quick menu, Bottom button strip, C-stick, ZL run toggle, ZR = item (Y), Circle pad D-pad, Volume, Menu music |
| Debug | FPS counter, Battle area, Battle camera, Save backups, GTS server picker, rows whose standard look is already the default (visible wilds, type hint, damage check, IV/EV, sharp text ...), and speed, compose and logging switches |

Since 29 December the tabs, row names, order and explanations are the same as in the SoulSilver port. Rows SoulSilver no longer
shows moved to the hidden Debug tab (press SELECT). No key was renamed, so an existing `config.txt` keeps working.

Wireless is automatic (see [Wireless &amp; online](#wireless--online)), so the old **Local wireless (test)** row is gone.

</details>

<details>
<summary><strong>Built-in defaults</strong></summary>

A missing `config.txt` line uses the `kCfgDefaults` table in `platinum3ds/platform/psp_ctru.c` if it lists the key, and
otherwise the settings app's own default. A line already in the file always wins, including OFF. The
[settings reference](platinum3ds/full/README_settings.txt) lists every key; where it and the code disagree, the code is
what the game reads.

Where a setting is shared with SoulSilver, Platinum uses SoulSilver's default. Heavier or experimental features start
off.

| If this line is missing | It starts as |
| --- | --- |
| Black 2 sprites (`b2_sprites`), Mobile PC (`mobile_pc`), Wild mix (`wild_mix`), Global Terminal (`global_terminal`), GBA slot (`slot2`, pak 1) | OFF |
| Native wide (`native_wide`), 60 fps battles (`fps60_battle`), Bottom size (`bottom_1x`) | OFF, OFF, FULL |
| Town life (`town_life`), DexNav search (`dexnav`), Daily tasks (`daily_tasks`), Weather look (`weather_fx`) | ON |
| 3D look (`stereo_look`) | CLASSIC |
| Battle area (`battle_area`), Battle camera (`battle_camera`) | OFF, WIDE |
| Sharp game text (`sharp_game_text`), Sharp panel text (`sharp_text`), Wide menu layouts (`wide_layouts`) | ON |
| Battle Y screen, Damage check, Move type hint, Hunt stats (ZR), Encounter counter, Shiny hunt suite | ON |
| Visible wild Pokémon (up to 4 at once), Wild Pokémon behave, Wild Pokémon call, Visible shiny sparkle | ON |
| Ambient weather, Seasonal trees, Event Pokémon w/o event, GTS server picker | ON |
| Reusable TMs, Field moves w/o HM, Repel prompt, IV/EV on summary, SELECT = reset, Skip intro on reset, Fast text 2X, ZL run toggle, Low battery warning, Tracker, Ribbon checklist, Celebrations | ON |
| Wide on GPU (`wide_gpu`) | SLIDER UP (on with the 3D slider up) |
| 60 fps field (`fps60` and its parts) | ON, with SoulSilver's tuned speed setup (3D worker thread, packets, transform cache, stereo right eye on the GPU) |
| Second screen GPU (`gpu_compose_b`), GPU sprite rotation (`gpu_obj_affine`), GPU fades (`gpu_b_fades`) | ON |
| Speed tweaks (`fps_tweaks`) | L7 |
| Sharp 3D (`g3_sharp`) | FAST AUTO |
| FPS counter | ON |
| Save backups | ON (eight-deep validated chain) |
| Audio style | DS RAW |
| ZR = item (Y), Cheats, Following Pokémon | OFF |

</details>

## Wireless &amp; online

| Path | In short |
| --- | --- |
| Automatic | No setting. Turn the 3DS wireless on and play. When the game starts local wireless (Union Room, Pokémon Center 2F, Underground with friends), the port uses 3DS-to-3DS local wireless; online services use the internet. The log shows `[WIRELESS] auto -> LOCAL` when it switches. |
| Local | Trades and battles between two consoles running the port. A real DS cartridge can't join this 3DS session. |
| Online | Community-server GTS through the [Poké Classic Network](https://pkmnclassic.net/) DNS, with SoulSilver's StarMe server picker (`gts_picker`). Still in progress on Platinum. |

Test wireless with copies of your save on both consoles: a trade writes the save through the game's own code. See the
[wireless guide](docs/WIRELESS.md).

## Status

**In active development.** Before the SoulSilver syncs, the port was played on a New 3DS: the core game, wide view, stereo
3D, and the GPU compositor have run on hardware across many test runs, logged in [`PROGRESS.md`](PROGRESS.md). SoulSilver's
platform layer and eight game-feature ports were merged on 25 November 2026, and testers have since run that build on
hardware. Their reports (on Discord) led to fixes to the settings app, the game font, and Black 2 sprites. **The December
2026 work has not been built or played**: the second sync (13 to 14 December), the bug sweep (15 December), and the naming
keyboard fix (16 December) were checked with syntax checks, patch checks, and host tests. Treat current main as untested,
and keep a copy of your save.

When [reporting an issue](https://github.com/unowncollectables/3ds-platinum/issues), include your console model and
`log.txt` or `log_crash.txt` from `sdmc:/3ds/platinum3ds/`. Never attach ROMs or saves.

**Discord.** Ask for help and post bug reports as pasted text on [Unown Collectables](https://discord.gg/VbCzqKkJcU). No
ROMs, dumps, BIOS files, keys, or saves.

<details>
<summary><strong>Recent changes · December 2026</strong></summary>

None of this has been built or played yet.

- **Second SoulSilver sync (13 to 14 December):** [Native wide, bottom size, and 60 fps battles](#native-wide-bottom-size-and-60-fps-battles),
  a small 3D slider dead zone, `[HITCH]` log lines for slow frames, and the battle Y screen only while a battle is live.
- **Game features:** [livelier visible wilds](#livelier-visible-wild-pokémon) with more behaviours, a type hint on doubles
  targets, and [Town life, DexNav, and Daily tasks](#town-life-dexnav-and-daily-tasks).
- **SoulSilver follow-ups (14 December):** weather sprites no longer park in the native wide border, and long notices wrap
  instead of cutting off.
- **Bug sweep (15 December):** Platinum's own place names are back (they had all shown as "-"), celebrations use Platinum's
  maps, a DexNav chain belongs to one species, turning daily tasks back on no longer credits steps made while they were
  off, the tracker has six roamer slots, the damage hint uses each move's own physical or special class, and there are no
  plain wild battles during the Great Marsh Safari Game. Also fixed: a wireless packet check, GPU and renderer leaks, and
  GTS name lookups and half-received replies. A failed GBA slot SD write is now reported instead of claimed as done.
  Settings rows now show what the code does, and about 105 keys are documented in the
  [settings reference](platinum3ds/full/README_settings.txt).
- **Settings app trimmed (15 December):** the "Pokémon menu X/Y" row is gone, and "Weather in strips" and "Audio stall
  fade" moved to the hidden Debug tab.
- **Naming keyboard (16 December):** with sharp game text on, a tester found that picking "e" entered "d". The naming screen
  now places each letter on its own key.

</details>

<details>
<summary><strong>Recent changes · November 2026</strong></summary>

- **SoulSilver platform layer:** the overworld 60 fps path, the 3D worker thread, GPU compose for the second screen,
  exact fades, sharp panel text, H-blank line scrolls (the water battle intro no longer crashes), the DS-exact audio
  mixer timing and DSP watchdog, a safer soft-reset order, a crash screen, and automatic wireless. Platinum keeps its own
  save backup chain, wide layouts, settings app, lower menu, and follower overlays.
- **SoulSilver-style settings app**, with its defaults (25 November), then fixes after the first hardware run: a crash
  opening the System tab, the game's own font and message box, and corner touches that the sync had dropped.
- **Battle Y screen and damage check**, **hunt stats on ZR**, **sharp game text**, **Mobile PC**, **Black 2 sprites**,
  **GBA slot / Pal Park**, **livelier visible wilds**, and **renderer speed-ups**, as described under
  [New from SoulSilver](#new-from-soulsilver).
- **Seasons and weather**, **event Pokémon without the event**, and the type hint, achievements, tracker, ribbons, and GTS
  picker fed from Platinum's own game data.
- **Black 2 sprites** (1 to 2 December, after tester reports): back sprites at Black 2's size, no flicker, stat-boost
  effects, and a back sprite size row.
- **Wide on GPU** restored on SoulSilver's compositor.
- `P3DS_InBattle` is now set from the first frame of every battle, not only once a wild battle's command menu opens.

</details>

<details>
<summary><strong>Experimental features and known issues</strong></summary>

- **The December 2026 work.** Not built or played yet: native wide, bottom size, 60 fps battles, town life, DexNav, daily
  tasks, the doubles type hint, the bug sweep, and the naming keyboard fix. Each new feature has its own
  switch. If something breaks, turn that row off or delete its line from `config.txt`.
- **The November sync.** Hardware runs by testers found and fixed several problems, but not every feature has been
  confirmed on a console. Mobile PC, the GBA slot, and Online GTS are the least tested.
- **60 fps and speed defaults.** These are SoulSilver's tuned values. Their frame rates were measured on SoulSilver
  hardware, not on Platinum.
- **Sharp game text.** On by default. Needs 1.25X or FILL scale. If text goes missing or looks doubled, turn it off.
- **Native wide.** Experimental. Some effects stop at the DS edges, and ALL mode shows some screens with black borders.
- **Wide on GPU.** Rotated or scaled sprites fall back to the CPU wide path; Foe Deeper's per-row depth is not applied on
  wide frames.
- **GBA slot.** The pak is picked in Settings and only read at start or after a soft reset.
- **Sharp 3D.** The 2× "sharp" mode was disabled on Platinum hardware in run 52; leave it alone unless testing.
- **Online GTS.** In progress.
- **Global Terminal** (Battle Videos, Box Data, Dress-Up, Rankings). Play > Global Terminal, off by default. Not yet tried on a console or the real server.

See [`docs/HANDOFF.md`](docs/HANDOFF.md) and [`PROGRESS.md`](PROGRESS.md) for test notes and the run-by-run log.

</details>

## Troubleshooting

- Only US Platinum Rev 1 works (not Rev 0, other regions, trimmed or patched files).
- Black screen at start: check that `platinum.nds` is in `sdmc:/3ds/platinum3ds/` and that you are on a *New* 3DS or
  New 2DS XL.
- Something looks or sounds wrong after a settings change: delete that line from `config.txt`, or the whole file.
- A feature from the SoulSilver syncs misbehaves: turn its row off (see [New from SoulSilver](#new-from-soulsilver)) and
  send the log.

## For developers

The port compiles the [pret/pokeplatinum](https://github.com/pret/pokeplatinum) decompilation through
[pspoke](https://github.com/IbrahimIrfan/pspoke), retargeted to devkitARM. `psp_*` names in the code are shims over
libctru and citro3d. Read [`AGENTS.md`](AGENTS.md) first, and [`PROGRESS.md`](PROGRESS.md) before changing audio,
threads, 3D, or save code.

<details>
<summary><strong>Repository layout</strong></summary>

| Path | What |
| --- | --- |
| `platinum3ds/platform/` | 3DS platform layer, shared with SoulSilver: main loop, input, renderer, GPU 3D and 2D, wide layouts, settings app, wireless, Slot 2, Black 2 sprites |
| `platinum3ds/full/` | Full-game link (`Makefile`) and [`README_settings.txt`](platinum3ds/full/README_settings.txt), the reference for every key |
| `pspoke-patches/` | Commits on pspoke (base in `BASE_COMMIT`) |
| `patches/`, `work_patches/` | Diffs of the generated tree (pokeplatinum names). `work_patches/overlays/` holds the game-side changes, `work_patches/native/` the renderer changes |
| `toolchain-3ds/` | Wrappers that make pspoke's build emit devkitARM objects |
| `followers/`, `forwarder/` | Following Pokémon extractor and HOME Menu assets, both built from your own ROMs |
| `scripts/`, `tools/` | Build scripts, the headless Azahar harness (`tools/emu_smoke.sh`), and save checks |
| `docs/` | [SoulSilver sync](docs/SOULSILVER_SYNC.md), [wireless](docs/WIRELESS.md), and [handoff](docs/HANDOFF.md) notes |

</details>

<details>
<summary><strong>How the SoulSilver sync was done</strong></summary>

The platform layer started in this repository. SoulSilver forked it on 25 October 2026 (Platinum run 80, `0e374ca`) and
went on for about 500 commits. **Phase 1** brought SoulSilver's layer back with a three-way merge against that fork
point, so Platinum's own later work (wide layouts, `wide_gpu`, frame pacing, follower hooks, lower menu, settings app)
was kept where it still applied. A few files were adapted rather than copied:

- `p3ds_ssglue.c` answers the hooks the shared layer expects. Zero means "that SoulSilver-only screen never happens here".
- `gpucomp.c` is SoulSilver's compositor. `frame_pacing` is replaced by its overlap path, `gpu_mbright` and
  `gpu_blend_3d` by speed tweak levels 3 and 4, and `wide_gpu` was re-ported onto it in phase 2.
- `widecomp.c` stays Platinum's, with `WC_StripHash` and `WC_MapColumn` added for sharp game text.
- `render3ds.cpp` takes SoulSilver's frame pipeline and keeps Platinum's settings app, wide layout engine, lower menu,
  bottom strip, and follower overlays.
- Save backups stay Platinum's: SoulSilver's chain validates HGSS save footers, so it is not used.

**Second sync (December 2026)** ported SoulSilver's later platform work (native wide, bottom size, 60 fps battles) by hand
into Platinum's renderer, plus the game-side features that came after phase 2, and was reviewed against SoulSilver's main
on 14 December.

**Phase 2** ported the game features. SoulSilver's game hooks are Python scripts that edit pokeheartgold sources;
Platinum has no hook runner, so each one became a unified diff of the matching generated pokeplatinum source under
`work_patches/overlays/`. Each feature was its own stacked branch and is listed hook by hook in
[`docs/SOULSILVER_SYNC.md`](docs/SOULSILVER_SYNC.md). New settings rows past index 33 need a `kGenDef` entry in
`render3ds.cpp`.

</details>

## Credits

- [unowncollectables](https://github.com/unowncollectables) leads the project and tests on hardware.
- [IbrahimIrfan/pspoke](https://github.com/IbrahimIrfan/pspoke) is the base this port is built on.
- [pret/pokeplatinum](https://github.com/pret/pokeplatinum) is the Platinum decompilation.
- [melonDS](https://github.com/melonDS-emu/melonDS) provides the 2D renderer, used through pspoke.
- The sister [HeartGold &amp; SoulSilver New 3DS port](https://github.com/unowncollectables/Pokemon-HeartGold-SoulSilver-New3ds)
  is where the shared platform layer grew up and where every feature in the November and December 2026 syncs came from.
- [GabeSud0/pokeplatinum-3ds](https://github.com/GabeSud0/pokeplatinum-3ds) inspired some lower-menu and menu layout
  ideas, borrowed later; this port was developed independently.
- [devkitPro](https://devkitpro.org/), libctru, citro3d, and [Azahar](https://azahar-emu.org/) provide tooling for
  development and testing. Claude, Grok Bot, and Codex contributed code, tooling, and documentation.
- Thanks to everyone who tests builds and shares logs. See [`THIRD_PARTY.md`](THIRD_PARTY.md) for full attributions and
  licences.

## Legal

This unofficial, personal-use fan project is licensed under the [GNU GPL v3](LICENSE). You supply the original game data
by dumping your own US Platinum cartridge (and, for the optional extras, your own SoulSilver, Black 2, and GBA
cartridges). The repository contains source code and documentation only. Game assets and trademarks belong to their
respective owners. Nintendo, Game Freak, Creatures, and The Pokémon Company have no affiliation with this project.
