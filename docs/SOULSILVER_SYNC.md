# SoulSilver -> Platinum sync

Platinum 3DS and SoulSilver 3DS share one platform layer (`platinum3ds/platform/`). It started in this repo; SoulSilver
forked it on 2026-10-25 (Platinum run 80, commit `0e374ca`) and then kept going for about 500 commits. This sync brings
SoulSilver's version of that layer back into Platinum with a three-way merge against that fork point, so Platinum's own work
since then (wide layouts, wide_gpu, frame pacing, follower hooks, lower menu, settings app) is kept where it still applies.

## Phase 1: platform layer (done, builds and links)

Carried over from SoulSilver, active as soon as the build runs:

| Area | What | Switch |
|---|---|---|
| 60 fps | in-between 3D picture in the overworld, hold, strips, VRAM, area, pipe | `fps60` and `fps60_*` (default ON) |
| 3D | worker thread (`g3thr.c`), packet shortcut (`g3packet.c`), transform cache, fast bounds, stereo GPU right eye (`g3s` shader), texture fence/safe, front overlap | `g3_*` (default ON, tuned values) |
| 2D | GPU engine B compose, exact fades, OBJ affine on the GPU, deferred output, overlap | `gpu_compose_b`, `gpu_b_fades`, `gpu_obj_affine`, `gc_direct` |
| Present | present pacing, screen hand-off, hidden-rows skip, 3D state cache | `present_pace`, always-on items |
| Text | sharp game text layer (`ss3ds_gametext.c`), sharp panel text | `sharp_game_text`, `sharp_text` |
| H-blank | line-scroll waves (water battle intro etc.) drawn by the renderer instead of crashing on a DS address | always |
| Audio | bit-exact DS mixer timing, even loudness, DSP watchdog, DSP released on exit, bounded fader | `audio_*` |
| Stability | soft-reset teardown order (workers joined first), log fsync, crash screen, watchdog for slow network | always |
| Save | unchanged on purpose: Platinum keeps its own validated 8-deep `.bak1-8` chain (SoulSilver's chain validates HGSS save footers and deletes `.bak2-8`, so it is not used) | `save_backup` |
| Wireless | automatic: local (UDS) or online (sockets) per session, decided by the game's own WM init; the Wireless setting is retired | automatic |
| GTS | StarMe server picker, last-seen deposit preview, login/log fixes | `gts_picker`, `gts_server` |
| Soft reset | (SoulSilver up to 08b73fd, 2026-11-25) wait for the old run's memory before carving heaps (`heapwait3ds.c`), stop leftover threads, DSP refcount fix, `[STALL]` lines | always |
| Perf | cached config lookups, boot speed check, zone prefetch, `[SPIKE]`/`[PERF4]` diagnostics | always |

Defaults: only platform / speed / display defaults came across (`kCfgDefaults` in `psp_ctru.c`). Anything that changes
Platinum gameplay (cheats, visible wilds, shiny odds, HM-free, ...) keeps Platinum's own default, so an existing
`config.txt` plays as before.

### Adapted, not copied

* `p3ds_ssglue.c`: Platinum's answers to the hooks the shared layer expects (title/Pokewalker/intro state, list cursor, field weather ...). Zero means "that SoulSilver-only screen never happens here".
  `P3DS_WideScreenName` is set to "naming" while the naming screen runs (2026-12-16, memprobe ApplicationManager_New hook + Heap_Free clear), so sharp game text places keyboard letters key by key as in SoulSilver; Platinum names no other screen.
* `gpucomp.c`: SoulSilver's compositor. Platinum's `wide_gpu` (GPU wide battle layout), `frame_pacing`, `gpu_mbright`, `gpu_blend_3d`, `gc_atlas16` are not on it. `frame_pacing` is replaced by the overlap path, `gpu_mbright`/`gpu_blend_3d` by fps_tweaks 3/4. `wide_gpu` fell back to the CPU wide layout after phase 1; phase 2 puts it back on this compositor (see below).
* `widecomp.c` is Platinum's (wide layouts, dirty lines, split). Added from SoulSilver: `WC_StripHash`, `WC_MapColumn` (sharp game text). `WC_ComposeObjStrips` (wide HP boxes) is a stub: Platinum has its own wide battle layout.
* `render3ds.cpp`: SoulSilver's frame pipeline (H-blank lines, 60 fps in-between present, sharp text, overlay timing, `[PERF4]`) with Platinum's settings app, wide layout engine, lower menu, bottom strip and follower overlays kept.

## Phase 2: game-side features

SoulSilver's game hooks are Python scripts that edit pokeheartgold sources (`pspoke/scripts/ss3ds_hooks.d/NNNN_*.py`).
Platinum has no hook runner: its game changes are unified diffs of the generated overlay sources
(`work_patches/overlays/<dir>__<file>.c.patch`, pokeplatinum names). Each group below is one branch / PR, stacked in order.
All new options default OFF; none of them writes the save.

| Group | SoulSilver | Platinum | Switch |
|---|---|---|---|
| Battle Y companion + hunt stats | 0030 catch counter, 0031 `P3DS_FoeInfo`, 0208/0211 `P3DS_DmgInfo` (`battle_controller_player.c`); render3ds `cyOpen`/`hsOpen` wiring | same snapshots in `battle__battle_controller_player.c.patch` (BattleMon fields instead of party reads: same values); render3ds input + present wiring, lower menu and bottom strip hidden while the overlay is up; Y in battle no longer opens the settings app | `catch_overlay`, `dmg_check`, `hunt_stats` (ZR; not while `zr_item` is on) |
| Sharp game text | 0289: `bg_window.c` glyph / fill / rect / scroll / upload hooks, `unk_02013534.c` TextOBJ copy | `bg_window.c.patch` (`Window_CopyGlyph`, `Window_LoadTiles`, affine copies, `Window_FillTilemap`, `Window_FillRectWithColor`, `Window_BlitBitmapRectWithTransparency`, `Window_Scroll`, `Window_Remove`, `Windows_Delete`), new `unk_02012744.c.patch` (`sub_02012C60` = SoulSilver's `sub_02013A50`) | `sharp_game_text`: **default OFF on Platinum** until it has been seen on hardware (SoulSilver ships it ON); Video tab row |
| Encounter chances / finder | 0209/0286/0287 build the Pokegear encounter finder and its chances | not ported: they are Pokegear (Johto map) screens. Platinum's settings Map tab ("Wild Pok&eacute;mon here") already lists every species of the current map with level range and chance per method since run 65, and the game's own Pok&eacute;dex area map covers "where does it live" | none |
| Mobile PC | 0293: BOXES chip on the HGSS party screen, `field_control.c` launches `PCBox_LaunchApp` mode 2 after the Hall of Fame, first-time unlock fanfare + dialog | `overlay005__field_control.c.patch`: `FieldInput_Process` (where the Start menu opens) runs a field task: fade out, `FieldSystem_OpenPokemonStorage` (`PC_MODE_MOVE_MONS`, no journal entry), map back + fade in. Trigger is a "Boxes" tile in the settings Quick menu (Platinum has no SoulSilver party chip). Gate `SystemFlag_CheckGameCompleted` (read only). **Not ported:** the party-screen chip and its zoom, and the one-time unlock fanfare/dialog | `mobile_pc` (Game tab), `mobile_pc_dev` (Debug tab) |
| Black 2 sprites | 0298 (`pokemon.c` note, `pokepic.c` palette + draw), 0299 (every picture), 0300 (`Battle_Run` HP/status feel); `b2sprites.c` + NARC reader link wraps | `b2sprites.c` copied (pack read from `sdmc:/3ds/platinum3ds/`, else SoulSilver's folder; pokeplatinum NARC names `NARC_ctor`, `NARC_AllocAndReadWholeMemberByIndexPair`, `NARC_ReadWholeMemberByIndexPair`, ...); `pokemon.c.patch` (`BuildPokemonSpriteTemplate`), `pokemon_sprite.c.patch` (`BufferPokemonSpritePlttData`, `PokemonSpriteManager_DrawSprites`; negative `scaleX` = flip), `battle__battle_main.c.patch` (`Battle_Main` sets `P3DS_InBattle`, `BATTLE_STATE_MAIN` reports HP/status). `BuildPokemonSpriteTemplateDP` (the DP-style pictures some screens ask for) is not hooked, so those keep the game's art. 2026-12-01: synced with SoulSilver 08fe5c1 (cache, area-average fit, move-effect copies via wraps of `SpriteSystem_NewSprite`, `PaletteData_LoadBufferFromFileStart`, `Sprite_Delete`, `SpriteList_Delete` and main3ds.c's `VramTransfer_Request` wrap); Platinum-only: battle back sprites at 2x (`b2_sprites` 1 = 2x, 2 = 1.5x, 3 = 1x). 2026-12-02: `genprof.py` re-run so `ov5prof.S` no longer defines `__wrap_NARC_*` / `__wrap_Sprite_Delete` / `__wrap_SpriteList_Delete` (with `PROF=1` and `--allow-multiple-definition` its trampolines were linked first and silently replaced the b2sprites.c wraps) | `b2_sprites` (Video tab) |

`P3DS_InBattle` on Platinum was only set once a wild battle's command menu opened; `Battle_Main` now sets it for every
battle from its first frame (the field coming back clears it, as before).

| `wide_gpu` on the SoulSilver compositor | (Platinum's own run 111-114 feature, dropped by phase 1) | `gpucomp.c`: Platinum's clip-rectangle quads, `drawBGWide` (plan column maps), WIDE_OBJS sprite shift / stretched edge, 3D layer at `32 + dx3d`, centre-only brighten/darken on BG0, 512x256 target freed for the field wide view (`P3DS_GcWideRelease`), all behind a `gW` flag inside SoulSilver's `P3DS_GcComposeA`. Wide frames always wait for their own draw: no deferred output, no overlap, no 60 fps in-between picture. A rotating/scaling sprite now sends a wide frame to widecomp's CPU path (Platinum's old compositor never drew them at all). FOE DEEPER's per-row shift is not applied on wide frames. `render3ds.cpp` reads `wide_gpu` again (default 1) | `wide_gpu`, `wide_gpu_precheck`, `wide_gpu_verify` (as before) |
| Slot 2 (GBA migrate / Pal Park) | 0294-0297: a GBA SLOT button and pak list on the HGSS continue menu, `ss3ds_ctrdg.c` virtual CTRDG, `ss3ds_slot2.c` pak list + work copy, overlay 74 `PmAgbCartridge*` wraps | new `p3ds_slot2.c`: the same virtual CTRDG link wraps (no game hook needed: Platinum's `ov97_02235D18.c`, `gba_migrator.c` and `main_menu.c` already use the NitroSDK CTRDG API) and the same work-copy rule (`slot2/<name>.gba` + `.sav` read only, the game writes `slot2-work/<name>.sav`). **Not ported:** the continue-menu GBA SLOT button and list; the pak is chosen in the settings app instead (`GBA pak` = n-th `.gba` by name) and applies at the next start / soft reset, when the main menu looks at the slot. A pak in the slot also turns on Platinum's own GBA-slot wild Pok&eacute;mon, as a real pak does | `slot2`, `slot2_pak` (Game tab) |
| Renderer speed-ups | 0277 (`GPU2D_Soft.cpp`: sprite priorities bucketed in one OAM walk per scanline, disabled sprites skipped first), 0278 (display-list cache probes a packed key array: ~10% of busy CPU time in SoulSilver's profile). 0279's MI trim does not apply (Platinum's `mi_memory.c` has no address-window walk); its party-move cache is for HGSS's `GetIdxOfFirstPartyMonWithMove` | new `work_patches/native/native-render-opt_GPU2D_Soft.cpp.patch`; 0278 merged into `native-stack-render_frontend.cpp.patch` (Platinum's display-list cache is the same code). Same pictures, less CPU | always |
| Visible wilds | 0281 step aside for NPCs / tile kept in transit / scatter after battle, 0282 herds, alarm calls, curious ones, rain splashes, 0283 families, dusk and dawn, rain species, chases, cave Zubat, quirks, clock-seeded randomness, 0284 shore battles, 0288 Safari Zone (all inside SoulSilver's 3,400-line hook 0110, a different design: map-object based state in the port) | Platinum keeps its own run 73 `wild_vis` (`p3ds_follower.h`, port-drawn quads, grass only) and gets the parts that fit it: never onto an NPC or another wild (the old tile stays taken until a step ends), an NPC walking onto one makes it step aside or slip away, clock-seeded spawns (always on with `wild_vis`); with `wild_vis_alive`: pace quirks (calm / lazy / lively), looking around, curious ones coming over and stopping next to a still player, lively ones stepping away, the old ones going home when the time of day changes; with `wild_vis_cries`: panned, distance-quiet calls. **Not ported:** herds and families (young ones drawn smaller), alarm calls, rain species and splashes, chases, cave fly-bys, surf/shore wilds and the Safari Zone (Platinum's wilds are grass only), and scatter after a battle (Platinum's wilds all leave when a battle starts) | `wild_vis_alive`, `wild_vis_cries` (Hunt tab) |

Nothing in phase 2 has been run on a 3DS or an emulator yet: each group is checked by compiling the patched overlay
object and linking `platinum3ds_full.elf` only.

## Settings app (2026-11-25)

The settings app (L+R+Y, or hold the top-left corner of the touch screen) is now SoulSilver's design (`ss3ds_settings_ui.h`):
tabs LOOK / BATTLE / PLAY / PALS / SYSTEM, SELECT shows DEBUG, a scrolling list with the selected row's explanation on the top
screen. Every row is still the same config.txt key. The hunt stats page, the "Wild Pokemon here" list and the quick menu are
rows that open those pages of the old app.

Defaults now follow SoulSilver's for every key the two ports share (`psp_ctru.c` kCfgDefaults: battle Y screen, damage check,
type hint, hunt counter + ZR stats, visible wild Pokemon with behave + calls, SELECT reset, skip intro, IV/EV on summary,
reusable TMs, field moves without HMs, repel prompt, fast text 2X, FPS counter, sharp game text, FOE DEEPER ...). A line in
config.txt still wins, so anything already set in the settings app keeps its value.

## Ambient weather and seasonal trees (2026-11-25)

SoulSilver's weekly seasons (0248/0261/0268/0280, inside its 0110 hook), rebuilt for Sinnoh in `p3ds_follower.h`:
`ambient_weather` gives outdoor towns and routes whose own weather is clear showers (snow in winter, more often on Route 210
north, Route 211 east and Celestic Town) from one roll per area name and three-hour window. Only the picture changes
(`ov5_021D5F7C` / the three weather calls in `fieldmap.c`); the saved weather is never written, so battles and scripts see the
game's own weather. `seasonal_trees` tints the leaves of Platinum's tree palettes (`tree01`, `tree2_*`, `tree3_*`,
`conttree*`, `g1_tree*`, found in the ROM's map_tex_set.narc) when an area loads (`area_data.c`). Both default ON, like
SoulSilver. Not ported: the Johto weather radar. Seasonal particles came with the third sync (2026-12-29).

## Event Pokemon without the event (2026-11-25)

SoulSilver's `event_any_mon` (Ilex shrine / Arceus scenes without event Pokemon), Platinum version: `scrcmd_item.c`
(`ScrCmd_CheckItem`: Member Card, Oak's Letter, Azure Flute, Secret Key count as in the bag) and `scrcmd.c`
(`ScrCmd_CheckDistributionEvent`: the Darkrai, Shaymin, Arceus and Rotom distributions count as received). Nothing is added
to the bag; the scripts' other conditions (game cleared, National Pokedex, ...) stay. Default ON like SoulSilver.

## Options that had no game data on Platinum (2026-11-25)

Earlier Platinum runs copied several SoulSilver platform features without the SoulSilver game hooks that feed them, so their
rows did nothing (or showed Johto content). Now fed from Platinum's game code:

| Option | SoulSilver hook | Platinum |
|---|---|---|
| Move type hint | 0121 + 0214 (`battle_input.c`) | `battle__battle_subscreen.c.patch`: `BattleSubscreen_SetupBackground` publishes `P3DS_MoveHint` while the move-select menu is up, clears it for any other menu |
| GTS server picker | 0270 (title menu: save's trainer id) | `main_menu__main_menu.c.patch`: `P3DS_GtsPreviewTrainer(TrainerInfo_ID(...))`. Without it the StarMe choice could never connect (`DWC_CheckValidConsole` needs it) |
| Achievements | 0145 + 0213 (`field_control.c`) | `achievements.c` list rewritten for Sinnoh (8 badges, Pokedex / Frontier / Hall of Fame milestones, Giratina, Platinum GameRecords ids); `p3ds_follower.h` `P3DS_AchFieldFrame` publishes every 2 s |
| Roamer + Day-Care tracker | 0120 (`field_control.c`) | `p3ds_follower.h` `P3DS_TrkFieldFrame` (roamers via `SpecialEncounter_*`, place names from the game's location bank, Day-Care compatibility / Masuda / egg); new settings page "Roamers & Day Care" (BATTLE tab) |
| Ribbon checklist | capture in `ss3ds_glue.c` | `applications__pokemon_summary_screen__main.c.patch` `SetMonDataFromMon` captures; `ribbons.c` groups ribbons by what Platinum can earn (Sinnoh Champ, Ability set, dailies, Gorgeous/Royal, Footprint, Effort, Super Contest) |

Checked and not needed on Platinum: 0197 (grey title options: Platinum only lists Ranger / Wii rows when such a device is
found, which never happens on a 3DS), 0226 steady music (HGSS soundplates), 0279 party move cache (Platinum's own HM check).

## Second sync (2026-12-13): SoulSilver 08b73fd..5a81efe

SoulSilver commits after the first sync, sorted. Branch `claude/project-thread-u1gbx7`.

### Ported (adapted for Platinum)

| SoulSilver | What | Platinum |
|---|---|---|
| 44b1ab5, 7722d4c, 59c2596, 5a81efe, patch 0316 | Native wide: 400x240 overworld at 1:1 (`native_wide` FIELD), 1:1 fixed battles/menus (ALL), edge colours, touch mapping, wide-cull box test, weather parked-OAM fix | `render3ds.cpp` hand port (Platinum's settings rows, lower menu and wide layouts kept), `g3gpu.c` / `g3soft.cpp` / `gpuscale.c` merged, `native-stack-render_g3_handler.cpp.patch` WideCull==2 box. The bottom screen stays portrait while the Platinum lower menu is up. LOOK tab rows "Native wide" and "Bottom size" |
| 5a81efe | Bottom size (`bottom_1x`): DS touch screen at 1:1 | `P3DS_MapTouch` in `main3ds.c`; sharp hint text off in 1:1 |
| 08d55bf | 60 fps battles (`fps60_battle`, default OFF) | `gpuscale.c` `P3DS_Fps60Scene`; BATTLE tab row |
| f8cf81d | 3D slider dead zone (on >= 0.08, off <= 0.03) | `p3dsSliderDz`, Platinum's `stereo_fake_toggle` kept |
| (several) | `[HITCH]` lines for slow frames, `present-start` crumb | `main3ds.c` `P3DS_ReportGap` |
| 3c185e9, c420073 | Battle Y companion only while a battle is live | `render3ds.cpp` cyOpen check |

### Already in Platinum

Black 2 sprites (e7ffaa8, 4329edb, 042ee0f, 11f909f, 08fe5c1: PR #45/#46), camera zoom (1926506), plain-edge wide fill (18f7d09).

### SoulSilver only

- README edits (663ed33): SoulSilver's own text.
- JOHTO panel, panel handles, Bag/Party panel (d3c7374, acdc1a5, 1975827, 3e4b78c, d231bac): HGSS touch-screen UI; Platinum uses its own lower menu.
- Pokewalker shiny lock (fb858b9): HGSS has the Pokewalker, Platinum does not.
- Thunder Stone fixes (15ac2ab, 6ddd62b): HGSS item scripts.
- b2sprites builder (e7fcd10): lives in SoulSilver's tools / patch-builder, not in this repo.

### Game-side features, Platinum versions (2026-12-14)

| SoulSilver | What | Platinum |
|---|---|---|
| 0306 | Doubles target type hint (`type_hint`) | `battle_subscreen.c` patch fills `P3DS_TargetHint` on the target-select menu; `render3ds.cpp` `drawTargetHint` |
| 0301-0305 | Visible-wild behaviours (`wild_vis_alive`) | `p3ds_follower.h` (water spawns, charge / back off, same-kind tag-along, parents, Abra, Ditto, Hoothoot, ghosts, swarm parade, shooting star, rainbow); `wild_encounters.c` helpers `P3DS_WildLeadInfo`, `P3DS_WildWaterTile`, `P3DS_WildTallTile`, `P3DS_WildSwarmSpecies`, `P3DS_WildPickSpecies` |
| 0309-0311 | Town life (`town_life`) | `p3ds_follower.h` partner moods and festivals, `P3DS_TownLifeFrame` from `fieldmap.c`; mart doors shut 22:00-04:00 in `field_control.c` (14 Platinum marts). Partner item finds left out: Platinum's `follower_items` already does that |
| 0312 | Daily and weekly tasks (`daily_tasks`) | `platform/tasks.c` (from SoulSilver, Sinnoh routes 201-223 by badge, no Bicycle goal), `P3DS_TaskFieldFrame` in `p3ds_follower.h` (GameRecords 0/4/7/8/9/10/11, `Bag_TryAddItem`), PLAY page "Task list" |
| 0313 | DexNav (`dexnav`) | `platform/p3ds_dexnav.h`, field side `P3DS_DexNavField` / `P3DS_DexNavMove` in `p3ds_follower.h`, boost `P3DS_DexNavBoost` in `wild_encounters.c`, egg moves `P3DS_SpeciesEggMove` in `daycare.c`, chain result in `encounter.c`; taps on "Wild Pokemon here" |

None of them writes the save beyond the game's own calls (task rewards via `Bag_TryAddItem`, the DexNav wild Pokemon's IVs / move /
item set on the battle's own wild Pokemon before the battle).

### Test card (log.txt)

Back up `platinum.sav` first. With every new row OFF the game should look and log as before.

1. Boot: `[FPS60] fps60_battle=0`, no new errors.
2. L+R+Y > LOOK > Native wide FIELD (wideview on), walk around: `[NATIVE] settings native_wide=1`, then `[NATIVE] 400x240 field eyes=...`.
   Expect more world at 1:1, buildings at the sides drawn (no pop-in band), weather in the sides without a stray tile.
3. Native wide ALL, open a battle and the bag: `[NATIVE] fixed screen eyes=...` and `[NATIVE] 1x fixed top=...` lines; 256x192 centre with edge colour fill.
4. Bottom size 1:1: `[NATIVE] bottom_1x=1`; tap menu buttons near their edges (touch should land where you tap), lower menu still full size.
5. BATTLE > 60 fps battles ON, start a battle: `[FPS60] fps60_battle=1 from settings`, smoother 3D in battle, no flicker on the switch back to the field.
6. 3D slider at its lowest notch: stays flat; slide up: one `[STEREO] on (slider 0.xx)`.
7. Any slow frame shows `[HITCH]`; send those lines if something stutters.

Game-side features (2026-12-14). Rebuild first: `python3 rebuild_obj.py overlay005/fieldmap.c overlay005/field_control.c
overlay005/daycare.c overlay006/wild_encounters.c encounter.c battle/battle_subscreen.c`, delete build/render3ds.o,
build/main3ds.o, build/logring.o, build/psp_ctru.o, then `make` (tasks.o is new).

8. Doubles: BATTLE > Move type hint ON, a double battle, FIGHT, pick a move: the target buttons get SUPER / RESIST pills. Log `[HINT] target menu`.
9. HUNT > Visible wild Pokemon ON + Wild Pokemon behave ON: `[WILD] wild_vis_alive=1`; watch for `charges your lv`, `tags along`,
   `went home` at the hour change, a Surf route spawning on water only.
10. PALS > Town life ALL: `[TOWN] town_life=1`. After 10 PM (3DS clock) walk at a Poke Mart door: toast MART CLOSED TILL 4 AM,
    `[SHOP] closed`; you stay outside. The follower should hop or show moods now and then (`[PARTNER]`).
11. BATTLE > DexNav search ON, open Wild Pokemon here on a grass route, tap a grass Pokemon: toast SEARCHING ..., frame on it.
    Walk on the route (don't run): `[WILD] ... is the DexNav search`. Battle it: `[DEXNAV] battle: species ...` then CHAIN 1.
    Run up to the next one: IT FLED! CHAIN LOST.
12. PLAY > Daily tasks TEST, then Task list: 3 daily and 2 weekly tiny goals. Walk / battle: `[TASK] DONE`, toast TASK: +1 ...,
    the item in the bag (`[TASK] reward paid`). Close the game from HOME and reopen: the list is the same (tasks.txt).
13. With all new rows OFF, platinum.sav must be byte-identical to a run without this build after the same steps.

## Third check (2026-12-14): SoulSilver 5a81efe..99f91b2

SoulSilver main had three new commits (Codex, Dec 13) after the second sync.

| SoulSilver | What | Platinum |
|---|---|---|
| 44ffa78 | Hidden weather sprites (y=192 parking) were wrapped into the native wide border at y=152 | Ported: `render3ds.cpp` wideWeather builds a `visible[]` list first (skips affine, disabled, window, bitmap, larger than 32, and wholly offscreen sprites) and wraps only those |
| 99f91b2 | Long notifications cut at 23 characters | Ported: `render3ds.cpp` toast buffer 96 characters, word wrap in both fonts (two-line notices balanced), field notices drawn below the location banner, notices over 23 characters stay 3 s (short ones 1.5 s); `prettyLab` keeps words longer than 15 letters; `p3ds_dexnav.h` no longer trims at 23 |
| 6eb11f2 | Town shower timing (patch 0317, key `long_showers`, LOOK row TOWN SHOWERS) | SoulSilver only: it retimes the shower timer of SoulSilver's `wild_vis_alive` ON + TOWNS mode (town residents per Johto town). Platinum's `wild_vis_alive` is OFF / ON with no town mode; Platinum's town showers come from `ambient_weather` (one roll per area and three-hour window), which this commit does not touch |

14. Native wide FIELD in the rain (Route 212 or ambient weather): no raindrops parked in a band near the bottom of the wide sides.
15. A long field notice (e.g. DexNav SEARCHING with a long name, or a festival): it wraps instead of cutting off, sits below the
    location banner when one shows, and stays about 3 seconds. Hotkey toasts (FPS ON) still look and time as before.

## Review before merge (2026-12-14)

- No SoulSilver commits after 99f91b2 at review time.
- Every changed platform file was syntax-checked against libctru / citro3d headers next to the same file from main (same stubs):
  no new errors or warnings in changed lines. Every changed game patch applies to pristine pokeplatinum and passes the strict check
  (implicit declarations as errors). tasks.c host test passes.
- Defaults: the visible-wild behaviours (0301-0305) and the doubles target hint (0306) ride on `wild_vis_alive` and `type_hint`,
  which psp_ctru.c `kCfgDefaults` already turns ON (SoulSilver defaults since the 2026-11-25 sync). So they are ON for a config.txt
  without those keys. Set Wild Pokemon behave OFF (HUNT) or Move type hint OFF (BATTLE) to rule them out. Rows 136-141 stay OFF.
- Fixed in the review: logring cfgTab entries for fps60_battle, town_life, dexnav, daily_tasks (no more UNLISTED lines), use
  counters for DexNav and tasks, route 216-217 task goals need 6 badges, unused tasks.c hash() removed, README defaults corrected.

## Third sync (2026-12-29): SoulSilver 99f91b2..c38618d

Nathan: "we need to unify this game with soulsilver like everything we can do to make them all on the same page" and "i want
platinum to get everything its missing". Method: three-way merge of the shared platform files (base 99f91b2), game hooks rewritten
for pokeplatinum. Compiled and linked in full with the new `tools/compile_check.sh`; **not run on a 3DS or an emulator**.

| What | SoulSilver | Platinum | Switch |
|---|---|---|---|
| Settings menu | `kTabs` | same tabs, order, names and explanations (`kPTabs`); rows SoulSilver no longer shows are in hidden DEBUG; no key renamed | - |
| Defaults | psp_ctru.c | `town_life`, `daily_tasks`, `dexnav` now start ON like SoulSilver (config.txt still wins). Daily tasks pay an item into the bag with the game's own Bag_TryAddItem | rows |
| 3D look | 717eb20 | g3soft.cpp merged | `stereo_look`, CLASSIC |
| Battle menu on GPU | da3eb75, e176f36 | gpucomp.c exact blend; Platinum's battle_subscreen.c uses the same 8/12 blend. `wide_gpu` paths kept | `gpu_b_alpha`, ON |
| Weather look | 0319 | p3ds_follower.h: soft rainbow and seasonal particles (Platinum had none). More petals/leaves on wooded routes, Floaroma (spring), Eterna City (autumn) | `weather_fx`, NEW |
| Wild mix | 0320, 0321 | wild_encounters.c, own table of Kanto/Johto/Hoenn Pokemon; "Wild Pokemon here", visible wilds and DexNav agree | `wild_mix`, OFF |
| Mobile PC, no Hall of Fame | 0331 | field_control.c; `mobile_pc_dev` retired | `mobile_pc`, OFF |
| Native wide sides, shiny flash to the edges, long setting texts | 98309b3, d538c39, 704d3d2 | gpuscale.c, render3ds.cpp, ss3ds_settings_ui.h | - |
| DS RAM window guard | 082afea | mkld.py: the link stops if the program ever reaches 0x027ffc00. Platinum ends at 0x025b82b4, so nothing had to move | - |

Wild mix check (host test over the ROM-free encounter data of the decomp, 154 maps, morning/day/night, before/after the Hall of
Fame): 115 maps get something, never over the budget, never a slot whose Pokemon would disappear, nothing in the Great Marsh.

Not ported, on purpose:
* The NATIVE **Battle layout** (hook 0346): Nathan does not use it ("it shrinks stuff"). Battle area and Battle camera are in, see below.
* Seasonal events: **Christmas** (0348-0353) and **Valentine's Day** (SoulSilver 663). Nathan does not want events on Platinum (2026-12-29).
* Task list page: Platinum's own page already shows the whole title.
* Encounter finder / Pokegear pages: Johto only (see phase 2).

Nothing went back to SoulSilver in this sync. Still Platinum only: Exp. Share for the whole party, Swap catch into party, RNG info.
The Black 2 back sprite size (`b2_sprites` 1-3) was a Platinum fix. SoulSilver's back sprites are fine as they are (Nathan,
2026-12-29), so it is not a gap to close there.

### Battle area and Battle camera (2026-12-29, SoulSilver hooks 0340-0345 and 0347)

L+R+Y > DEBUG. `battle_area` 0 OFF (default), 1 CAMERA, 3 LIVE (2 reads as CAMERA). `battle_camera` 0 CLOSE, 1 WIDE (default), 2 HIGH.
Used from the next battle on. Never touches the save.

| Piece | Where on Platinum |
|---|---|
| Notes the place, holds the field a few black frames | `field_battle_data_transfer.c`, `encounter.c` (wild, trainer, Safari, Pal Park, catching tutorial) |
| Camera behind the player during those frames | `overlay005/fieldmap.c` |
| Picture, sky, haze, log | `platform/battlearea.c` |
| LIVE: keeps the camera frame's triangles, draws them each battle frame | `g3gpu.c`, `g3soft.cpp` |
| Shows it: wide layout on the GPU / on the CPU / 4:3 GPU / 4:3 CPU | `gpucomp.c` (`P3DS_GcCapWide`, tag blend) / `widecomp.c` (`WC_SetCap`) / `gpucomp.c` / `GPU2D_Soft.cpp` hook |
| Soft shadow under the foe | `pokemon_sprite.c`, `g3soft.cpp` `shLookup` |
| Upright flat trees and signs turn to the camera | `full/sbc_bby_port.py`, `build/p3ds_sbc.o` |

Different from SoulSilver, because Platinum's battles use its own 320-wide layouts:
* The wide compositors draw the picture across all 320 columns themselves. SoulSilver adds it to the side strips afterwards.
* With LIVE on, `wide_gpu` also runs with the 3D slider down, because LIVE is drawn by the GPU. A frame the GPU cannot take (window
  effects such as the ball throw) shows the still picture.
* The platforms are part of the same background layer, so they are hidden with it. SoulSilver's platform recolouring is not ported.

Limits:
* With the slider up, the wide layouts show the place at one depth in both eyes. Only the 4:3 view moves it back per eye.
* Native wide ALL: the margins outside the 320 px battle keep the edge colour.
* The Elite Four, Battle Frontier, Distortion World and Giratina keep the game's art, and so do link battles.
* LIVE needs 512 KB of video memory. Without it the still picture stays (log `[BATTLEBG] live: no VRAM`).

## Global Terminal (2026-12-30): SoulSilver 664

Toggle `global_terminal` (L+R+Y > PLAY > Global Terminal), default OFF. Not run on a 3DS, an emulator or the real server.

* On SoulSilver the screens had to be translated and the command was closed by a hook. On Platinum both were there all along: the
  decomp's overlays 61 and 62 are compiled, and so is the DS network client (`lib/gds`). That client uses a non-blocking connect,
  which reports nothing useful on the 3DS, and a Nintendo service token.
* `platform/p3ds_gds.c` replaces the client under its own function names (`ov61_0222DCDC` .. `ov61_0222E08C`). Port of
  `ss3ds_gds.c`: the server, port, key table, commands and sizes are identical in both games. The token is sent as zeros.
* `P3DS_GdsResolve` (p3ds_net.c): the community DNS's answer for Nintendo's name, then pkmnclassic.net (not with StarMe picked).
* `scrcmd.c` ScrCmd_2F6 asks `P3DS_TerminalOpen()`: toggle, no cheats, Wi-Fi. Otherwise a toast says why and the script's own way
  back to the field runs. With the toggle OFF the machines no longer try to connect. A save with no Wi-Fi login is sent to the GTS first.
* `overlay061/ov61_0222B008.c`: the game moved the main arena to make a heap for the DS sockets, which here would hand out memory the
  game heaps already use. It now only allocates the block (SoulSilver does the same).
* The connect screen before the machines is the game's own Wi-Fi login, the same calls as the GTS, so it needs the GTS login to work.
* PC test: `tools/gds_test.c` + `tools/gds_server.py` (key table read from pokeplatinum's own file): all pass.
