Platinum 3DS v1.0 - settings (sdmc:/3ds/platinum3ds/config.txt)
================================================================
Put one setting per line, like:   wideview=1
Anything not in the file uses its default. Delete a line to go back to the default.
If something looks or sounds wrong after a change, delete that line (or the whole config.txt).

VERSION 1.0 (run 100)
  Every option below can be changed in the settings app (L+R+Y); the selected row now shows a short help line on the
  top screen. Experimental/diagnostic options live in the hidden Debug tab (press SELECT in the settings app).
  New in 1.0:
  lower_menu=0      Keys tab "Bottom icon menu". 1 = GabeSud0's bottom-screen icon menu (MAP, POKEMON, BAG, TRAINER,
                    POKEDEX, POKETCH, SAVE, OPTIONS + two item squares) drawn around the field's lower screen, which
                    sits in the panel on the left. Tapping a button opens that start-menu entry (same path as the
                    settings Menu tab); the item squares press Y (registered item); MAP and POKETCH have no action
                    yet. Touches inside the panel go to the game as before. Only in the field; off = nothing changes.
                    Icons are read from your ROM (graphic/menu_gra.narc). Default 0.
  heap_fast=1       (run 101, Debug "Fast heap free") skips a slow table scan on every game heap free when it cannot
                    find anything (same result); shorter load hitches (battle end, menus). Read at startup.
  dc_flush_skip=1   (run 102, Debug "Skip game cache flushes") skips the game's DS cache flushes, which do nothing
                    useful on the 3DS port. Read at startup. 0 = flush as before.
  lower_menu MAP opens the Bag (Town Map is in Key Items); POKETCH switches to the next Pokétch app.
  field_prof=0      (run 101, Debug "Load-hitch profiler") logs the slowest game functions of any frame >= 70 ms ([PROF]).
  Settings app top screen shows your play time (read from the game's data, never written).
  splash_ms=3000    the boot credits now list Unown Collectables, 3DS Homebrew Dev, pspoke/pret and GabeSud0
                    (A skips). credits_splash=0 turns it off.
  log_level=1       periodic diagnostic lines (wide haze, GPU-compose stereo, bottom skip, present skip, tearfix)
                    are only written at log_level=2 ("Log detail" in Debug); perf summaries stay.

HOTKEYS (hold L and R, then press the button; the game never sees these presses)
  L+R+SELECT  cycle screen scale: 1:1 / 1.25x / fill (remembered) - happens when you let go of SELECT
  L+R+X       wide view on/off (see more of the overworld at the sides)
  L+R+A       (does nothing: sharp 3D is disabled)
  L+R+START   FPS counter on/off - happens when you let go of START
  L+R+START+SELECT  soft reset, like the original game (the scale/FPS toggles do not fire with it)
  L+R+X+Y     save debug screenshots (BMP files) to the SD card
  L+R+Y       SETTINGS MENU (the game pauses). Up/down = choose, left/right or A = change, B or START = close.
              Changes: FPS counter, wide view, scale, C-stick mode, ZL run, ZR item, circle pad as D-pad,
              wide view effects, log detail, camera zoom, 3D strength, and the speed options below
              (fast upload, fast 3D convert, split top). The list scrolls (10 rows shown). They apply when you
              close the menu and are saved to config.txt.
  A small box at the top of the screen confirms each toggle.

FOLLOWING POKEMON (run 58)
  follower=0        1 = the first Pokemon in your party walks behind you in the overworld, HGSS style (HGSS sprites,
                    all 493 species, shiny colours, forms, female variants). Default 0 (new; turn it on to try it).
                    (Menu: FOLLOWING POKEMON)
                    Needs followers.bin next to the game in sdmc:/3ds/platinum3ds/ (made on the box from YOUR
                    SoulSilver ROM by followers/extract.py). Without that file the follower is simply off.
                    It is drawn by the port only: it is not a game object, is never written to your save, has no
                    collision and is invisible to the game's scripts. It hides on the bike, while surfing/using field
                    moves, in the Distortion World, while a story partner walks with you, and after warps / scripted
                    movement until you take your next step. Eggs don't follow.
  follower_behind=1 1 = the follower is always drawn behind you (no more covering your legs when it walks behind
                    you going up). 0 = old run-58 order. Default 1.
  follower_debug=0  1 = draw it two tiles right of the player (alignment test only). Default 0.
  follower_slot=0   which party Pokemon follows: 0 = LEAD (first in the party), 1-6 = that party slot. An empty slot
                    or an egg falls back to the lead. Stored in config.txt only, never in the save. Default 0.
                    (Menu: FOLLOWER SLOT)  [run 61]
  follower_talk=0   1 = press A while standing still and facing your follower: a short text box ("BOOTS IS HAPPY TO
                    BE WITH YOU!", 8 different lines) appears at the bottom of the top screen for ~2.6 s. Drawn by the
                    port over the picture: no game message, no script, nothing saved; it never shows if the game
                    starts something itself (hidden item, sign) and disappears when you move or a script starts.
                    Default 0. (Menu: FOLLOWER TALK)  [run 61]
  follower_sidefix=1  walking left/right the follower now faces the way it walks (run 58-60 showed the side views
                    mirrored the wrong way round). 0 = old look. Default 1.  [run 61]

PICTURE
  cam_zoom=0        overworld camera distance: -2 / -1 closer, 0 original, +1 / +2 farther (-14%..+16%). Zooming out
                    also makes fog areas look foggier. Default 0. (Menu: CAMERA ZOOM, applies at once)
  stereo_strength=0 3D slider depth: 0 = normal, 1 = 1.5x, 2 = 2x deeper (whole 3D world incl. people/Pokemon in the
                    overworld; battle backgrounds follow). Default 0. (Menu: 3D STRENGTH)
  gpuscale=1        screen scale at start: 0 = 1:1, 1 = 1.25x, 2 = fill. Default 1.
  wideview=0        1 = wide view in the overworld (more world at the sides). Default 0 (off).
  wide_cull=1       with wide view: also draw buildings/objects in the side areas. 0 = off. Default 1.
  land_fastload=1   with wide view: load new map blocks in one step (less pop-in at the corners). 0 = off. Default 1.
  wide_fadefix=1    with wide view: the side areas fade to black/white together with the screen on area changes
                    (no early peek at the new area). 0 = off. Default 1. (Only used when wide_fx=0.)
  wide_fx=0         with wide view: the side areas copy the middle picture's brightness, fades, wipes, flashes and
                    weather. SLOW (about 14 ms per frame on hardware) and can copy menu edges into the sides.
                    0 = off (wide_fadefix is used instead). Default 0.
  wide_fill=1       with wide view: screens without real wide 3D (battles, title, bag/party/Pokedex menus) fill the
                    sides with a soft mirrored copy of the picture's edge instead of black bars. Looks poor and can copy menu
                    edges into the sides. 0 = black bars (the run 54 look). Default 0.
  wide_menus=1      (run 65) with wide view and 1.25x: menus, battles, the title and other 2D screens fill the full
                    400 px width by continuing the DS's own background tiles past the screen edges (same 1.25x size as
                    the overworld, not mirrored, not blurred; fades/brightness follow). Sprites are not continued.
                    Costs about 0.3-1 ms per frame (unchanged frames reuse the last strips). 0 = off (wide_fill / black
                    bars as before). Default 1.
  wide_weather=1    "Weather in strips": row moved to the hidden DEBUG tab 2026-12-15 (SELECT in the app shows it); unchanged otherwise.
  native_wide=0     (2026-12 SoulSilver sync) Experimental. L+R+Y > LOOK > Native wide. Needs wideview=1.
                    OFF (0) keeps the usual 1.25x picture. FIELD (1) shows the 400x240 overworld at 1:1 (more world,
                    sprites look smaller). ALL (2) also shows battles, menus and movies at 1:1 on the top screen
                    (256x192 centre, edges filled from the picture's own edge colours, some screens have black borders).
                    Only the 3D overworld shows extra scenery; some effects stop at the DS edges. Default 0.
                    Log: [NATIVE] lines.
  bottom_1x=0       (2026-12 SoulSilver sync) L+R+Y > LOOK > Bottom size. FULL (0, default) fills the 320x240 touch
                    screen as before. 1:1 (1) centres the DS's 256x192 touch screen at its own pixels; taps in the
                    margins are ignored. The lower menu, port settings and catch overlay keep full size. Independent
                    of native_wide.
  encounter_test=1  (run 65, DEBUG ONLY) every step on any tile starts a wild grass battle. Default 0. Leave off.
  fog3d=1           DS 3D fog (Route 210 etc.; also in the wide view sides). 1 = done by the 3DS GPU's fog unit,
                    practically free. 2 = the run 55 exact method (much slower, about 6-10 ms per frame in fog areas
                    and on the title). 0 = no fog. Default 1.
  stereo_2d=2       3D slider, battles/menus: how far the background layers sit behind the screen (text, menus,
                    HP boxes stay at the screen). 2 = GENTLE (new default: back layer 3 px, middle 1-2 px per eye
                    at full slider). 1 = STRONG (run 55-60: 12 / 9 px - far more depth than the battle Pokemon
                    themselves have, which made the Pokemon look doubled/ghosted against the background).
                    0 = FLAT. Default 2. (Menu: BATTLE 3D DEPTH)  [run 61]
  wide_haze=1       with wide view: a 2D haze/fog layer that the game blends over the 3D world (foggy areas) is
                    continued into the side areas (tint measured from the picture's own edges, applied by the GPU;
                    ~0.1 ms). 0 = off. Default 1. (Menu: WIDE HAZE)  [run 61]
  battle_monobj_hide=1  fixes the Pokemon showing twice while a Poke Ball is thrown in battle. 0 = off. Default 1.
  res3d_test=0        (2 = try the 2x-supersampled "sharp 3D" again (smoother 3D edges); it was disabled in run 52 after garbage on hardware; run 49 fixed the depth cause. Test only; needs a restart. Look at [3DRES] lines in log.txt)
  tex_postvblank=1  3D sprites pick up their new picture in the same frame (fixes the one-frame coloured box
                    when getting on the bike, and late sprite frames). 0 = off. Default 1.
  fps60_battle=0    (2026-12 SoulSilver sync) L+R+Y > BATTLE > 60 fps battles. 1 = the same in-between 3D pictures as
                    the 60 fps overworld, while a battle runs. Default 0. Log: [FPS60] fps60_battle=.
                    (Also from the sync, always on: the 3D slider now switches 3D on above about 8% and off below 3%,
                    so the lowest notch stays flat (log [STEREO] on (slider ...)); slow frames log a [HITCH] line.)
  stereo_depth=1    3D-slider depth for the 3D scene. 0 = flat 3D layer. Default 1.

SPEED (all safe defaults; only change if something looks wrong)
  gpu_swizzle=1     the finished screens go straight to the 3DS GPU (no CPU colour-swap pass per screen). Picture is
                    identical. 0 = old way. Default 1. (Menu: FAST UPLOAD)
  fast_conv=1       faster conversion of the 3D picture for the 2D compositor (same result, bit for bit). 0 = old.
                    Default 1. (Menu: FAST 3D CONVERT)
  split_top=1       3D slider OFF only: the top screen is composed by two CPU cores (top half / bottom half). Biggest
                    gain in battles and menus. 0 = one core (old). Default 1. (Menu: SPLIT TOP (MONO))
  bottom_skip=1     reuse the bottom screen picture when nothing changed (faster). 0 = always redraw. Default 1.
  present_skipbot=1 skip re-uploading an unchanged bottom screen (faster). 0 = off. Default 1.
  bottom_refresh=8  after scene changes, fully redraw the bottom screen for this many frames. 0 = off. Default 8.
  early_b=1         draw the bottom screen while the GPU draws 3D (faster). 0 = off. Default 1.
  split_top=0       1 = split the top-screen drawing over two CPU cores (2D/no-3D-slider only). Experimental,
                    untested on hardware. If the top screen shows a seam or wrong half, set 0. Default 0.
  rom_cache_mb=32   game data kept in RAM (MiB) to shorten loading hitches. 0 = off. Default 32 (uses less
                    automatically if memory is short: 24/16/8...).
  zone_prefetch=1   while you stand/walk around, quietly load the data of the areas you usually go to next, so
                    area changes hitch less. It learns as you play (first visit to an area is not faster) and
                    remembers in sdmc:/3ds/platinum3ds/prefetch.bin (safe to delete any time). It pauses while
                    the game loads, while saving and while the log is written. To turn it off: zone_prefetch=0.
                    Default 1.

SAVING
  save_anim=2       2 = our SAVING box replaces the game's save text; 1 = small corner box; 0 = off. Default 2.
  save_seq=2        2 = our box (with our YES/NO) covers the whole save prompt; 1 = without our YES/NO;
                    0 = show the game's own save text. Default 2. (The save itself is always the game's own.)
  save_minms=1500   how long (ms) "SAVING" shows at least. Default 1500.

BUTTONS (New 3DS)
  Circle pad  walks like the D-pad (4 directions, small dead zone).
  ZR          uses your registered key item (same as Y, e.g. the bike).
  ZL          running on/off (with it on you run without holding B; hold B to walk). A box shows RUN ON / RUN OFF.
  C-stick     works like the D-pad (walk, menus). With cstick_mode=1: up/down = Poketch side button instead.
  Soft reset (L+R+START+SELECT) closes the save file cleanly and restarts the game. If your homebrew loader can't
  restart it, the game just closes (nothing is lost; start it again).

CONTROLS / TOUCH
  cpad_dpad=1       circle pad moves like the D-pad. 0 = off. Default 1.
  zr_item=1         ZR = Y (registered item). 0 = off. Default 1.
  zl_run=1          ZL toggles running. 0 = off. Default 1.
  cstick_mode=2     C-stick: 0 = off, 1 = up/down flick presses the Poketch button (overworld only),
                    2 = C-stick moves like the D-pad (walking and menus, same as the circle pad). Default 2.
                    (the old cstick_poketch line is ignored now.)
  menu_combo=1      L+R+Y opens the settings menu. 0 = off. Default 1.
  fps_counter=0     FPS counter shown at start (the menu saves this; L+R+START still toggles). Default 0 (run 64).
  soft_reset=1      L+R+START+SELECT soft reset. 0 = off (the combo does nothing). Default 1.
  hotkey_swallow=1  hide hotkey presses from the game. 0 = off. Default 1.
  touch_latch=1     catch very quick taps on the touch screen. 0 = off. Default 1.

SOUND
  audio_latency=16  sound buffer (lower = less delay, higher = safer against crackles). Default 16.
  audio_lead=8      output buffer; if sound crackles, try 16. Default 8.
  audio_adapt=1     keep sound smooth when the game slows down. 0 = off. Default 1.

LOGGING
  stereo_blobdiag=0 with the 3D slider up, logs [STEREO] blob lines and saves stereo_blob_*.bmp once if one eye
                    shows a black patch the other doesn't (for the black-blob report). 1 = on. Default 0 since run 113.
  gpu_compose=2     GPU 2D compositor for the TOP screen (engine A). Default 2 since run 61 (was 0; you confirmed on
                    hardware that it runs much better). 0 = off (old CPU path, unchanged).
                    1 = ANALYZE: only writes [GPUC] statistics lines to log.txt.
                    2 = GPU: frames that use only "simple" 2D features (text BGs, 3D layer, plain sprites, no
                        windows/blending/brightness/mosaic) are drawn by the 3DS GPU with a tile cache; every other
                        frame (battles with effects, fades, Cut, ...) uses the old CPU path automatically.
                        Azahar: overworld composite 14 ms -> 5.5 ms, pixel-identical (run 60).
                    3 = VERIFY (debugging): picture comes from the old path, the GPU result is made too and compared
                        pixel by pixel; log.txt gets "[GPUC] verify" lines, the first mismatches are saved as
                        gpuc_mmN_cpu.bmp / gpuc_mmN_gpu.bmp. Slower than 0. (Menu: GPU COMPOSE)
  gpu_compose_stereo=1  with gpu_compose=2 and the 3D slider up: overworld frames are GPU-composed for BOTH eyes
                    (before run 61 the 3D slider always forced the slow CPU path: ~17 ms, 25 fps). 0 = old.
                    Default 1. (Menu: GPU COMPOSE 3D)  [run 61]
  menu_audio=1      music and sounds keep playing while the L+R+Y settings menu is open (the game itself stays
                    paused). 0 = frozen like before. Default 1. (Menu: MENU MUSIC)  [run 61]
  speedcheck=1      at boot (New 3DS only), log.txt gets [perf] lines saying whether the 804 MHz / L2 speed-up request was
                    accepted and how long the same small jobs take on core 0, core 2 and core 1 (integer job: ~35 ms at
                    804 MHz, ~105 ms at 268 MHz), plus a verdict line. Costs ~0.3 s at boot at 804 MHz (~1 s at 268).
                    Core 1 shows -1 (no thread yet: its share is only requested later). 0 = skip. Default 1.  [run 81]
  log_level=1       1 = short log.txt; 2 = detailed diagnostics (writes much more to the SD card and can cost
                    some speed - only for bug hunting). Default 1.

Everything else in old config files (stereo_c1, steal_b, gpu3d, tearfix, rb_sync, ...) is for diagnosis only;
leave it out unless asked.

stereo_edgefix=1        (run 62, default 1) 3D slider + wide view: keep the 3D triangles that the per-eye stereo
                        shift brings on screen at the far left (right eye) / far right (left eye). Fixes the thin
                        black sliver at the left edge of the right eye. 0 = old behaviour.

fog_animfix=1           (run 64, default 1) Fixes the player's walk animation freezing (or facing the wrong way)
                        after a seamless map change such as Route 210 South -> North in the fog. The game freed the
                        player's walk-frame table while the sprite still used it; the port now keeps it. 0 = old.

credits_splash=1        (run 64, default 1) Boot credits "Patch by Unown Collectables & 3DS Homebrew Dev" on the top
                        screen while the game starts (drawn by the port in the game's own font, read from your
                        ROM). A skips it. 0 = off.
splash_ms=2000          (run 64) Splash length in ms including fades (300..5000).

ui_gamefont=1           (run 64, default 1) Port text boxes (follower talk, toasts, save box, settings app) use the
                        game's own font and message-box frame, read from your ROM at start. 0 = old port font.
ui_frame=0              (run 64) Which of the game's 20 message-box frames the port boxes use (0..19).
settings_app=1          (run 64, default 1) L+R+Y opens the touch settings app on the bottom screen (tabs Video /
                        Speed / Game (2 pages: tap the tab again) / Cheats / Menu / Map; tap a cell to change it,
                        L/R switch tabs, B closes). The game is paused while it is open; the Poketch comes back
                        when it closes. Menu tab: tap Pokemon / Bag / Pokedex / Trainer card / Save / Options to
                        open the game's own screen. Map tab (run 65): where you are and a grid of this map's wild
                        Pokemon - each with its party icon (read from your ROM), encounter chance (the game's slot
                        rates, duplicates summed) and level range - in sections Grass / cave (day or night table),
                        Surfing, Old Rod, Good Rod, Super Rod. Tap the panel for the next page. Built once per map
                        when you stand still; swarms and the Poke Radar are not included. 0 = the old text list on the top screen.
fast_text=0             (run 64, default 0 = off) 2, 3 or 4: the game prints that many letters per frame. Stops at
                        every pause / button prompt, so no text is skipped. Also in the settings app (Game tab).
reusable_tms=0          (run 64, default 0) 1 = TMs are not used up when you teach them. Also in the settings app.
follower_gap=1          (run 64, default 1) The following Pokemon walks a bit farther back (more for big Pokemon), so
                        it no longer covers your head. 0 = old spacing.
follower_area_talk=1    (run 64, default 1) With follower_talk=1: what your Pokemon says depends on where you are
                        (town, route, cave, lake, legendary place), the weather, the time of day and its type.
follower_cry=1          (run 64, default 1) Your Pokemon cries when you talk to it (the game's own cry sound).
follower_items=0        (run 64, default 0) 1 = now and then, after you talk to it, your Pokemon finds a common item
                        (Potion, Poke Ball, Repel, berries ...). It is put in your Bag the normal game way, so your
                        save stays a normal Platinum save. At most once every 120 steps.
follower_ballpop=1      (run 64, default 1) After a door, warp or cutscene your Pokemon comes out of its ball: the
                        game's ball sound and it grows in for a moment. 0 = it just appears.
settings_touch=1        (run 66, default 1) Overworld touch shortcuts in the bottom screen's corners where the Poketch has
                        no screen or button. Touch and HOLD about 0.3 s: top-left = this settings app (same as L+R+Y),
                        top-right = Pokemon (party), bottom-right = Bag. Party and Bag are the game's own screens, opened
                        through the game's own Start menu (same as the Menu tab), so saving works normally. A short tap
                        in a corner does nothing. 0 = off.
Cheats tab (run 67, every cheat OFF by default, stored in config.txt; values written to the save are ones real
Platinum accepts):
cheat_money=1           Infinite money: in the overworld your money is kept at 999,999 (the game's own maximum).
cheat_catch=1           Always catch: every Poke Ball thrown in a wild battle catches (the game's own "always catch" result).
cheat_shiny=1           Every wild Pokemon is shiny (uses the game's own Poke Radar shiny code; Cute Charm/Synchronize kept).
cheat_eggs=1            Fast eggs: eggs in your party hatch after a few steps (egg cycles set to 0, the normal hatch event).
cheat_exp=1 / 2         EXP boost: battle EXP x2 / x3.
cheat_candy=1           Rare Candy 99: in the overworld your Bag is topped up to 99 Rare Candies (the Bag allows 999).
cheat_no_encounters=1   (run 64) no random wild battles.
Debug tab (run 67): the old Speed tab (fast upload, fast 3D convert, GPU compose, GPU compose 3D, log detail) is hidden;
press SELECT inside the settings app to show / hide it. The config.txt keys still work as before.
Run 67: config.txt is read from the SD card once and then kept in memory (it used to be re-read after every map
change / battle, ~13 ms each on hardware).
lid_sound=1             (run 64, default 1; run 65 sounds) Closing the lid plays the game's Poke Ball recall
                        (return) sound, opening it the Poke Ball release (send-out) sound - the same sounds as in battle
                        (overworld only; the music keeps playing / resumes). NOTE: those two sounds are in the game's battle
                        sound bank, which the game doesn't keep loaded in the overworld; when they can't start (always so far
                        in testing) the game's overworld Poke Ball sound (the Poke Center ball sound) plays instead. 0 = silent.
lid_test=1              (run 65, DEBUG ONLY) fakes a lid close / open about 5 and 7 s into the overworld. Default 0.
summary_ivs=1           (run 64, default 1) On the summary's Skills page (the stats page) press Y to show / hide a box
                        with the Pokemon's IVs and EVs, in the order HP/Atk/Def/SpA/SpD/Spe. Read only.
                        Also in the settings app (Game page 2).
repel_prompt=1          (run 64, default 1) When a Repel wears off and you still have one, after the game's "Repel's
                        effect wore off" message you are asked "Use another Repel?" (Up/Down, A = yes, B = no).
                        Yes uses it exactly like the Bag does (one taken from the Bag, normal Repel length).
                        Uses the kind you used last (else Repel, Super Repel, Max Repel). Game page 2 of the app.
cheat_no_encounters=0   (run 64 cheat, default 0) 1 = no random wild battles while walking / surfing; Sweet Scent and
                        Great Marsh mud encounters are blocked too. Fishing, Honey trees and scripted /
                        legendary Pokemon are unchanged.
                        Nothing is written to your save. Settings app, Cheats tab.

Run 73
  wild_vis=0          visible wild Pokemon in grass (port-drawn, nothing saved); walking into one starts that battle
  wild_vis_max=2      how many at once (0..4)
  wild_vis_test=0     debug: one wild_vis_species sprite 2 tiles in front of the player (drawing test, no battle)
  wild_vis_species=25 species for wild_vis_test
  wild_vis_replace=0  1 = random grass encounters are off while wild_vis is on (only the visible ones battle)
  (no new key) wide_weather copies only grouped weather particles (no cursor / lone sprites); wide_edgefill is off
  indoors and only extends repeating background; wide_menus continues only the screen background layer; wide-view
  strips hold still during attack screen shake. 3D vertex buffer raised (Spear Pillar cutscene abort).
cheat_pp=0  (1 = your moves use no PP in battle; runtime only)
cheat_speed=0        (1 = holding B runs at bike speed; runtime only)
cheat_walk_walls=0   (1 = hold R while walking to pass through walls/objects; warps and ledges still work)
cheat_time=0         (0 off, 1 morning, 2 day, 3 evening, 4 night: overrides time-of-day only; the save clock is untouched)
catch_overlay=0      (1 = in a wild battle, press Y at the command menu for the Ball tab: species, nature, ability, IVs, Pokerus, HP/status, catch odds)
  SoulSilver sync: Y now opens the SoulSilver battle screen as an overlay (the battle keeps running): wild info, catch odds,
  hunt page; in a trainer battle the foe's moves/PP/ability/item and its team's HP.
dmg_check=0          (1 = adds a rough damage / speed page to the battle Y screen, singles only)
hunt_stats=0         (1 = ZR in the field opens the hunt stats overlay; needs hunt_counter; ZR stays the item button while zr_item=1)
sharp_game_text=0    (1 = every game text window, both screens, drawn at the 3DS resolution instead of the stretched DS picture;
                      needs a scale mode (1.25X or FILL). SoulSilver's sharp text hook (0289) ported to bg_window.c. Off by default
                      on Platinum until it has been checked on hardware; toggling applies to text already on screen)
mobile_pc=0          (1 = SoulSilver's Mobile PC: the settings Quick menu gets a "Boxes" tile that opens the game's own PC box
                      app (Move Pokemon, like a Pokemon Center PC) from the field, any time you have a Pokemon (no Hall of Fame
                      needed since 2026-12-29). Not in the Mystery Zone, Great Marsh, Pal Park or Distortion World)
mobile_pc_dev         (retired 2026-12-29, ignored: Mobile PC no longer waits for the Hall of Fame)
wild_vis_alive=1     (default 1, the SoulSilver default in psp_ctru.c kCfgDefaults; 0 = off. 1 = visible wild Pokemon behave (SoulSilver): each has a pace, they look around, curious ones come over when
                      you stand still and stop next to you, lively ones step away when you come close, and they go home when the
                      time of day changes. Always on with wild_vis now: they never walk onto people, step aside when someone
                      walks onto them, and spawns differ after a Continue)
wild_vis_cries=1     (default 1, SoulSilver default; 1 = visible wild Pokemon within 7 tiles call now and then, panned and quieter further away)
                     (2026-12-14 second sync, SoulSilver 0301-0305, with wild_vis_alive: more behaviours. Water ones stay on water,
                      some charge a lead that is weaker and back off from a stronger one, one of the kind you have with you comes
                      over and tags along, parents come back for young ones, Abra teleports, Ditto drops its disguise, Hoothoot
                      hoots on the hour, night ghosts drift by, swarm species parade, shooting stars and rainbows. Pictures and
                      sounds only; the battle is the one the game would give for that species. Log [WILD] and [LIFE])
stereo_look=0        (2026-12-29, from SoulSilver. L+R+Y > LOOK > 3D look: overworld depth with the 3D slider up. 0 CLASSIC, 1 DEEP
                      (real depth, nearest things at the screen), 2 POP (you at the screen, the ground in front pops out). Live)
weather_fx=1         (2026-12-29, SoulSilver 0319. L+R+Y > LOOK > Weather look. 1 NEW: a soft rainbow after daytime rain (needs
                      wild_vis_alive) and petals, seed fluff, leaves or snowflakes by season on clear days (needs ambient_weather).
                      0 CLASSIC: the old rainbow, no particles. Live. Log [WEATHER], [LIFE])
wild_mix=0           (2026-12-29, SoulSilver 0320/0321. L+R+Y > PLAY > Wild mix. 1 = a few of the rarest grass, cave, surf and
                      Good/Super Rod slots get a Kanto, Johto or Hoenn Pokemon that fits the place: about 10% of grass encounters
                      (5% surf/rod), 15% (10%/20%) after the Hall of Fame. Only slots whose own Pokemon also lives in another slot,
                      so nothing goes missing. Never the Great Marsh, Trophy Garden, Unown rooms, Old Chateau or Poke Radar patches.
                      The "Wild Pokemon here" list, visible wilds and DexNav show them too. Live. Log [WILDMIX])
battle_area=0        (2026-12-29, SoulSilver 0340-0347, experimental. L+R+Y > DEBUG > Battle area. 1 CAMERA: the place you are in, seen
                      from behind you, stands in for the battle background; 3 LIVE: the same place drawn again by the 3DS each
                      frame with a slow camera sway. The platforms are hidden with the old background. Elite Four, Battle Frontier,
                      Distortion World and link battles keep the game's art. 2 = 1. From the next battle on. Log [BATTLEBG])
battle_camera=1      (L+R+Y > DEBUG > Battle camera: 0 CLOSE, 1 WIDE (your trainer's eyes), 2 HIGH. Only with battle_area on)
gpu_b_alpha=1        (2026-12-29, from SoulSilver. L+R+Y > BATTLE > Battle menu on GPU: the see-through battle menu on the touch screen
                      is blended by the GPU, same colours as the CPU. 0 = CPU as before)
town_life=1          (default 1 since 2026-12-29, SoulSilver's default; 2026-12-14, SoulSilver 0309-0311. L+R+Y > PALS > Town life. 0 OFF, 1 ALL, 2 SHOPS, 3 PARTNER, 4 FESTIVALS.
                      SHOPS: the Poke Mart doors stay shut from 10 PM to 4 AM ("MART CLOSED TILL 4 AM"; you just don't walk in,
                      nothing in the save changes). PARTNER: the following Pokemon has moods by weather, season and place, hops
                      and looks at things. FESTIVALS: on holiday dates (New Year, Valentine's, spring, summer, moon viewing,
                      Halloween, winter, the holidays) a toast, confetti or fireworks, and now and then a seasonal visible guest.
                      Applies within 4 s. Log [TOWN], [SHOP], [PARTNER], [EVENT])
dexnav=1             (default 1 since 2026-12-29, SoulSilver's default: nothing happens until you tap a name; 2026-12-14, SoulSilver 0313. L+R+Y > BATTLE > DexNav search. Needs wild_vis=1. Open "Wild Pokemon here"
                      and tap a grass or cave Pokemon to search for it (a frame shows the searched one, the title shows the
                      chain); tap it again to stop. The next visible one that steps out on a map where it lives right now is that
                      species, 4-7 tiles away. Sneak up: running or cycling within 3 tiles makes it flee and the chain is lost.
                      Win or catch to raise the chain: extra shiny rolls, 1/2/3 perfect IVs at chain 5/10/20, egg moves from the
                      game's own egg move list and held items. Sometimes a brilliant one (sparkles, +1 perfect IV, egg move).
                      The boost is made by the game's own Pokemon_SetValue / CalcStats on the wild Pokemon before the battle;
                      the chain lives in sdmc:/3ds/platinum3ds/dexnav.txt, never in the save. Log [DEXNAV])
daily_tasks=1        (default 1 since 2026-12-29, SoulSilver's default; 2026-12-14, SoulSilver 0312. L+R+Y > PLAY > Daily tasks, page "Task list". 0 OFF, 1 ON, 2 TEST (tiny goals
                      to try it out), 3 SYNC (write tasks.txt on every change). Three goals a day and two a week: walk, battle
                      wild Pokemon or trainers, catch (any, a type, on a route), fish, plant berries, hatch eggs. Goals follow
                      your badges, so they are always doable. A finished goal pays an item (Heart Scale, PP Up, Rare Candy,
                      berries, stones, Nugget ...) into the bag with the game's own Bag_TryAddItem; a full bag keeps it waiting.
                      Progress is read from the game's record counters and kept in sdmc:/3ds/platinum3ds/tasks.txt. Platinum
                      has no Bicycle step record, so SoulSilver's cycling goal is left out. Log [TASK])
slot2=0              (1 = a virtual GBA game pak in the DS GBA slot, as on a DS Lite: put your own GBA ROM dump and its save
                      in sdmc:/3ds/platinum3ds/slot2/ as <name>.gba + <name>.sav. The first time, the save is copied to
                      slot2-work/<name>.sav and the game only ever reads and writes that copy (Migrate from / Pal Park takes the
                      six Pokemon out of the copy; your original .sav is never written). Gives the "Migrate from" row on the main
                      menu (after the National Pokedex, same language) and Platinum's GBA-slot wild Pokemon. Applies at the next
                      start / soft reset)
slot2_pak=0          (which .gba in slot2/ is in the slot: 0 = first by name, 1 = second, ...)
b2_sprites=0         (1 = SoulSilver's Black 2 / White 2 animated Pokemon sprites, in battle (full size, slower at yellow/red HP,
                      still while asleep or frozen) and in every other Pokemon picture (fitted into the game's 80x80 box).
                      Needs sdmc:/3ds/platinum3ds/b2sprites.bin, made from your own Black 2 / White 2 ROM by SoulSilver's
                      tools/b2sprites/build_pack.sh (the builder's Black 2 step); SoulSilver's sdmc:/3ds/soulsilver3ds/b2sprites.bin
                      is used when Platinum's folder has none. Read once per battle; no pack = the game's own sprites.
                      2 / 3 = ON with your own Pokemon's battle back sprite at 1.5x / 1x. 1 (ON) draws it at 2x, Black 2's own
                      battle size (its back sprites are made at half resolution). Move-effect copies (stat changes,
                      Intimidate, tints) follow the same size, cropped to the game's 80x80 box)
battle_anim_speed=0  (1 = skip plain move animations; Fly/Dig/Dive/Bounce/Shadow Force/Transform/Substitute/Minimize still play)
Run 76
  battle_anim_speed=2  (also makes the HP bar drain 3x faster; damage and end values unchanged)
  display_capture=1    (screen capture used by the Spear Pillar / Distortion World transition; 0 = old behaviour)
  dw_depth=2           (Distortion World 3D depth: 0 off, 1 subtle, 2 moderate, 3 strong; eases in over ~0.75 s)
  dw_debris=0          (1 = drifting debris and dust over the Distortion World, with depth in 3D)
  dw_unease=0          (1 = occasional uneasy line from your Pokemon in the Distortion World; text only)
  dw_cry=0             (1 = a distant Giratina cry now and then in the Distortion World)
  hunt_counter=0       (1 = counts wild encounters per species in hunt.txt next to config.txt; shown on the Ball tab)
  tod_tint=0           (1 = soft evening / night tint outdoors; follows cheat_time when set)
  bottom_vramgen=1     (Underground fix: bottom screen redraws when its VRAM is written; 0 = old reuse)
  Ball tab now also lists Dusk and Net Ball odds. Log adds [PERF3] (worst frame, bottom reuse) every ~10 s.
  item_ping=0          (1 = soft Poketch dowsing blip when a hidden item comes within 2 tiles; read-only)
Run 77
  touch_menu=0         (1 = touch and hold the bottom-left corner of the bottom screen for 0.3 s in the overworld: quick menu
                        with Pokemon / Bag / Pokedex / Trainer card / Save / Options, Map tab next to it; uses the real Start menu)
  dw_roll=0            (1 = Distortion World: ~400 ms damped tilt plus a small 3D depth pulse when you move to a new gravity plane)
Run 78
  bottom_strip=0       (1 = overworld only: Menu / Wide / Ball / Set buttons in the bottom border below the Poketch; taps there never reach the Poketch. Wide toggles wide view for this session only)
Run 79
  (no new keys) The HOME Menu .cia (make cia) uses the same sdmc:/3ds/platinum3ds/ config.txt, platinum.sav and log.txt as the .3dsx.
Run 80
  text_hold_b=0        (1 = holding B prints text instantly and advances finished text boxes; never picks yes/no or menu choices)
  text_auto=0          (1 = text boxes advance by themselves after ~1.5 s; choices still wait for you)
  wide_layouts=0      (run 84, test; settings app Wide tab "Wide menu layouts": 1 = menus laid out across the wide screen, as GabeSud0's port does, at the 1.25x scale. Party menu first; other screens may look off)
  wide_early=1        (run 95, settings Debug tab "Wide layout early": with wide_layouts=1, widecomp draws the wide screen while engine B renders and the unused melonDS engine A pass is skipped. Same pixels; menus/title ~40% less composite time in the emulator. 0 = old order. Not used with stereo, display capture or a synchronous engine B)
  wide_stereo=1       (run 97, Debug tab "Wide layout 3D depth": with wide_layouts and the 3D slider up, the right eye gets its own wide picture with the right-eye 3D layer, so battles keep slider depth. 0 = right eye copies the left (run 96: flat, a little faster))
  wide_stereo_par=1   (run 97: that right-eye picture is composed on core 2 while the main thread does the left eye. 0 = both on the main thread)
  wide_dirty=1        (run 98, Debug tab "Wide redraw changed lines": widecomp redraws only lines whose inputs changed, plus a rolling 8-line refresh. 2 = verify against a full redraw (slow, logs mismatches), 0 = full redraw (run 97))
  wide_dirty_regs=1   (run 100, Debug tab "Ignore timing registers": wide_dirty hashes only the registers widecomp reads, so VCOUNT/DISPSTAT/3D/capture register changes no longer force a full redraw. 0 = hash all 0x80 bytes (run 99))
  wide_early_check=1  (run 99: wide_early is only used when widecomp will accept the frame; a declined frame in stereo (Poke Ball send-out) no longer falls to the slow serial right-eye redraw. 0 = run 98)
Run 88
  shiny_suite=0        (settings app Extra tab "Shiny hunt suite": 1 = shiny hunt counters in hunt.txt (encounters, since last shiny, soft resets, time, shinies), a chime + flash when a wild shiny appears, and a hunt panel on the Ball tab: Left/Right species, X twice reset, A export CSV to hunts/)

wide_3d_alpha (Debug, default ON): wide layouts draw 3D fade-ins such as battle send-outs themselves instead of the slow path. OFF = old behaviour.

hunt_async_save (Debug, default ON): the shiny-hunt file is written in the background, removing the ~70 ms drop at wild battle start.
field_prof (Debug): OFF (default since run 113) / ON / AUTO - AUTO profiles 8 s after each battle start/end.
wide_split (Debug "Wide compose on 2 cores", default ON, run 105): in mono (3D slider off) the wide-layout compose (battles, menus) is shared by the main thread and the core-2 worker: the changed lines are dealt out to the two halves. Same picture as one thread (tools/widecomp_split_test.c). Needs wide_early=1 and wide_dirty=1; stereo is unchanged (right eye already on core 2). 0 = one thread.

wireless (Game tab "Local wireless (test)", default OFF): 1 = the game's DS wireless (Union Room, Pokemon Center
2F trades/battles, Underground with friends) runs over 3DS local wireless, 3DS to 3DS only (another console running
this port; real DS consoles can't join, see docs/WIRELESS.md). Takes effect the next time the game turns wireless on
(entering the Union Room or the Underground). OFF = exactly as before: a radio with nobody in range. Test with
copies of your save on both consoles; a trade writes the save through the game's own code. Log tag [WIRELESS].
battle_log (Debug "Battle frame log", default ON, run 106): in battles and menus every frame over 40 ms logs the [SPIKE] stage breakdown (own 200-line cap). 0 = only frames over spike_ms (70).

g3_conv_split (Debug, default ON): with the slider up the right eye's 3D convert runs on core 2.
stereo_flat_fallback (Debug, default OFF): slider up, frames the wide view can't draw (battle intro) show no depth instead of rendering twice.

wide_windows (Debug, default ON): the wide view draws screens that use DS windows (battle intro) itself.
Run 110 (Debug tab):
gpu_direct3d "GPU 3D direct" (default ON): the 3D layer stays on the GPU when GPU compose draws the frame (no readback). From the SoulSilver port.
gpu_blend_3d "GPU blend by 3D" (default ON): GPU compose also takes blend frames next to the 3D layer (battles); translucent move effects blend like the DS.
Run 111 (Debug tab):
wide_gpu "Wide on GPU" (OFF / SLIDER UP / ALWAYS, default SLIDER UP): with the 3D slider up, the wide battle and menu layout (side panels, HUD at the edges) is drawn on the GPU for both eyes. Rotated sprites and the battle intro still use the CPU.
gpu_mbright "GPU fades" (default ON): GPU compose does screen fades itself.
Run 112: fixed the overworld wide view (it was lost after the first 3D-slider-up wide screen in Run 111). No new settings.
Run 113: clean-up.
Removed: wide_split_r ("Right eye on 2 cores") and stereo_gpu_battle ("3D battles on GPU", the 4:3 mode). Both were OFF by default; old config.txt lines with them are ignored.
Diagnostics: field_prof (Debug "Load-hitch profiler") now defaults to OFF (was AUTO); stereo_blobdiag now defaults to 0; the [3DLAYER] pixel count only runs with Log detail FULL.
Kept ON: battle_log ([BATT] summary per battle plus up to 40 [SPIKE] lines). The [BATT] line now also counts the log lines written during that battle.
To turn diagnostics back on: Debug tab (SELECT in the settings app) -> Log detail FULL, Load-hitch profiler ON/AUTO.
Run 114 (Debug tab):
wide_gpu_precheck "Wide GPU blend check" (default ON): wide-layout frames with an alpha blend the GPU compositor can't draw (the opening cutscene right after launch) now use the CPU wide path again, as they did before Run 111. With the 3D slider up, those frames had been falling back to the slow serial right eye (about 15 fps for the first 6 seconds). OFF = Run 113 behaviour.
Run 115 (Debug tab):
dex_wide "Wide Pokedex" (default OFF): the Pokedex now uses the DS layout (side bars), because its wide layout needed a full CPU redraw every frame (30-42 ms on hardware). ON = the wide Pokedex as in Run 114.
Run 116 (diagnostic build): dex_wide now defaults to ON again (wide Pokedex, still slow). While the Pokedex is open, the log gets one [WCPROF] line per second showing where the wide redraw time goes. Nothing to change in the settings: just open the Pokedex for about 10 seconds, then send log.txt.
Run 117 (Debug tab):
wide_stereo_flat2d "Copy eye when 3D empty" (default ON): with the 3D slider up, wide screens with no visible 3D (the Pokedex) are drawn once, split across both cores, and copied to the right eye, instead of being drawn in full twice. OFF = Run 116. The [WCPROF] lines are still logged while the Pokedex is open.

Run 118 (Debug tab):
frame_pacing "Frame pacing" (default 0 = OFF): 1 = FIXED (GPU compose shows the frame before, never waits for the GPU), 2 = ADAPTIVE (no latency while frames are on time, FIXED for a while after a slow frame). OFF = Run 117. The one-frame lag is never used on wide frames or while the wide view is on (no lag there, only the overlap). Boot guard: a start with it on that never reaches 300 frames leaves sdmc:/3ds/platinum3ds/fp_boot.flag and the next start turns it OFF.

gc_atlas16 "16-bit 2D tiles" (default 0 = OFF, Debug tab, restart): GPU compose stores 2D tiles as 16-bit RGBA5551 instead of 32-bit. Less memory and bandwidth; colours can differ very slightly from the CPU path. Untested on hardware. Boot guard: a start with it on that never reaches 300 frames leaves sdmc:/3ds/platinum3ds/gc16_boot.flag and the next start turns it OFF (the log says how far that start got).

Run 118 (Game tab, all default 0 = OFF, no save format change):
exp_share_all "Exp. Share: whole party": party Pokemon that didn't fight get the same Exp. as the ones that did (not Eggs or fainted ones).
auto_run "Auto-run": you run without holding B; hold B to walk. With the ZL run toggle also on, it goes back to normal.
catch_swap "Swap catch into party": catching with a full party asks whether to add the new Pokemon; YES lets you pick who goes to the PC instead. Not in the Safari Zone or Pal Park. Untested on hardware: back up your save first.

Run 119 (shiny suite extras, all default 0 = OFF, nothing written to the save):
shiny_rate "Shiny odds" (Hunt tab): 0 = 1/8192 (original), 1 = 1/4096, 2 = 1/2048, 3 = 1/1024 for wild Pokemon (grass, surf, fishing, Honey trees, scripted wild battles). Uses the game's own shiny code; the extra roll is the port's own, not the game's RNG.
wild_vis_shiny "Visible shiny sparkle" (Hunt tab): with wild_vis on, a visible wild Pokemon can be shiny (same odds); it sparkles in the grass, the shiny chime plays, and its battle is that shiny.
battery_warn "Low battery warning" (Hunt tab): battery at 1 bar or less and not charging -> "BATTERY LOW: SAVE NOW" once a minute, hunt counters written to the SD.
rng_info "RNG info (hunt stats)" (Debug tab): the hunt panel shows the game's first RNG seed, its current state and the advances since. Read only; seeds differ from a real DS.
With shiny_suite on, the hunt panel also shows the odds for the situation (wild / shiny_rate / Poke Radar chain), shiny Pokemon in the party and the Day Care eggs' odds (Masuda 1 in 1639).

Run 120 (Hunt tab, both default 0 = OFF; from the old claude/next branch):
reset_skip_intro "Skip intro on reset": 1 = after a soft reset (L+R+START+SELECT) the game skips the logos, title and credits splash and stops at Continue / New Game (you still press A). 0 = the original reset.
select_reset "Hold SELECT = reset (battle)": 1 = holding SELECT for about 0.2 s in a wild battle does a soft reset, for a worn START button. Not in the overworld, menus or trainer battles. The first 6 SELECT presses are logged ([BOOT] SELECT pressed ...) to check why it may not fire.

==== Run 121 (SoulSilver Batch 1 ports) ====
Ported from unowncollectables/Pokemon-Soulsilver-New3ds:

SPEED_TWEAKS (fps_tweaks) — Debug, default OFF (0). Cumulative levels 2..7:
  2 reserved (SS Bottom-menu skip; no-op on Platinum)
  3 force GPU master-brightness fades (gpu_mbright)
  4 force GPU 3D translucency blend (gpu_blend_3d)
  5 CPU trims reserved for later; 6 reserved
  7 pixel passes on two cores (par.c P3DS_ParFor) for the 3D readback convert
  Safe-boot: if fps_tweaks.pending is left behind (hang/crash before 600 frames),
  the next boot forces fps_tweaks=0. Level 1 lean flush is NOT in the menu
  (hung on SS hardware); only fps_leanflush=1 in config.txt.

G3_SHARP (g3_sharp) — Debug, default OFF. 0 off / 1 SHARP (res3d=2) /
  2 FAST 3D / 3 FAST AUTO (drop to 1x when stereo End avg >34.8 ms).
  Sharp 3D was disabled on Platinum hardware (run 52); leave OFF unless testing.

AUDIO_STYLE (audio_limiter) — default DS RAW (3). 0 OFF / 1 CLEAN / 2 LIGHT / 3 DS RAW.
  DS RAW = plain s16 hard clip, no gain riding (closest to the DS).
AUDIO_STALLFADE (audio_stallfade) — default ON. Row moved to the hidden DEBUG tab 2026-12-15 (SELECT in the app shows it). Fades out after ~0.5 s with no
  game sound pump; fades in on resume / wake. DSP re-apply after sleep + watchdog.
AUDIO_GAIN — live volume 4..10 (default 10).

Also: skip-intro soft-reset frame-0 stall fix (engine B reclaim after 150 ms) +
400 ms pause before relaunch so the next boot does not OOM.

==== Run 122 (SoulSilver Batch 2) ====
STEREO_DEPTH (stereo_depth) — default DEPTH (1). FLAT = uniform parallax; DEPTH = per-vertex.
SAVE_BACKUP — now 8 rotating validated backups (was 3), also 2 s after each in-game save and at exit.
EXPORT_SAVE (save_export) — action: A copies verified platinum.sav to export/ on the SD (read-back check).
Crash log: unclean previous run kept as log_crash.txt; clean exit rotates to log_prev.txt.
Quit: write/close save BEFORE tearing down threads (SS run 102).

==== Run 123 (SoulSilver Batch 3 + Gabe menu APIs) ====
TYPE_HINT (type_hint) — default ON (SoulSilver default in psp_ctru.c kCfgDefaults). FIGHT-menu effectiveness badges from P3DS_MoveHint (battle_subscreen.c hook), and in double battles SUPER / RESIST pills on the target buttons (P3DS_TargetHint, 2026-12-14). Pictures only.
  2026-12-14 (SoulSilver 0306): in a double battle the target-select screen also gets the pill on each target (SUPER / RESIST / NO EFFECT
  for the move you pressed). Log [HINT] target menu.
RIBBON_CHECK — default OFF. X on summary for ribbon checklist (needs summary glue; inert until hook).
CELEBRATIONS — default OFF. Holiday/birthday particles (Platinum map ids since 2026-12-15; use celeb_test=N to force).
ACH_TOASTS — default ON, as in SoulSilver (the menu row read OFF until 2026-12-15 while toasts were on; the row now shows ON). Achievement unlocks need publish hook.
TRACKER — default OFF. Roamer/daycare (HGSS Johto map UI; data publish hook not on Platinum yet).
PM_SHORTCUTS — no effect on Platinum yet (needs a game hook like SoulSilver 0123). Row removed from the settings app 2026-12-15; the key is still read.
Gabe lower-menu panel APIs: SetPanel/SetTabs/SetPanelRuns/etc. stubbed in lowermenu.c (from pokeplatinum-3ds); full bag/party/save/options panels need Gabe game patches 0035-0041.
Settings already had scrolling tabs+tooltips (runApp); new rows use that.

==== Keys not described above (listed 2026-12-15) ====
global_terminal=0  L+R+Y > PLAY > Global Terminal (2026-12-30). Experimental, online.
  ON opens the machines of the Global Terminal in Jubilife City: Trainer and Battle Video Rankings (1F), Box Data and
  Dress-Up (2F), Battle Videos (3F), on the community server the GTS uses. Needs Wi-Fi and every cheat off. What you
  send there (a video, a box, a dress-up photo, your trainer name) is public. OFF (default): a toast says how to turn
  it on. Log lines: [GDS].

The code reads these keys too. Defaults are what the code uses when the line is missing (Dec 15 2026). Most are
diagnostic switches kept from past runs: leave them out of config.txt unless you are testing that part.
Settings-app rows (shown in the app, not described above):
  ambient_weather=1  event_any_mon=1  follower_emotes=1  follower_friend_talk=1  follower_idle=1  gts_picker=1
  hm_free=1  log_max_kb=1024  seasonal_trees=1
3D engine and 60 fps (g3soft/g3gpu):
  cull3d=1  fog_hole=1  fps60_area_dbg=0  fps60_hold=1  fps60_pipe=1  fps60_strips=1  fps60_vram=1  g3_batchcull=1
  g3_boxtest_force=0  g3_fast_bounds=1  g3_fastxform=1  g3_front_bg=1  g3_front_ov=1  g3_gputime_dbg=0
  g3_guardclip=0  g3_packets=1  g3_prof=0  g3_raw_split=0  g3_reuse=1  g3_smooth_dbg=0  g3_stereo_gpu=1
  g3_stereo_share=1  g3_thr_texfence=2  g3_thr_texsafe=1  g3_thread=1  g3_wake=1  g3_wbuf=1  g3_wmax=(see code)
  g3_wmode=2  g3_xf_map=0  g3_xfcache=1  gpu3d_async=(see code)  gpu3d_cpuclip=1  gpu3d_flipy=(see code)
  gpu3d_texflip=(see code)  gpu3d_zinv=(see code)  res3d_lindepth=0  sprite_depth=0  stereo_clamp=1  tex_pagecheck=0
  vram_frame_gen=1
Screen, GPU compositor and wide layouts:
  async2d=1  bottom_bump=1  bottom_menu=1  comp_excl=0  core1_limit=(see code)  fast_tabs=1  gc_direct=1
  gpu_b_fades=1  gpu_blend=1  gpu_compose_b=1  gpu_compose_stereo_nf=1  gpu_direct3d_wide=1  gpu_obj_affine=1
  map_zoom=0  menu_button=1  menu_grey_unsupported=1  mode0_border=1  present_pace=1  scalesrc_dbl=1  sharp_text=1
  stereo2d_par=1  stereo_fake=0  stereo_fake_toggle=0  vsync=0  wide_battle=0  wide_boxes=0  wide_gpu_verify=0  wide_menu_screens=0
  wide_pc=0  wide_pokedex=0
Audio:
  audio_ceiling=14000  audio_even=1  audio_interp=1  audio_rate=(see code)  audio_volramp=1  steady_music=1
ROM cache, boot and logging:
  boot_prefetch=1  dump_eyes=-1  dump_frame=(see code)  rom_ra_kb=(see code)  verbose=(see code)  verbose_boot=0
Network:
  gts_server=0 (1 = use the server chosen in the GTS picker)
Debug / test switches (leave out of config.txt):
  dbg_onehit=0  dbg_wild_double=0  follower_items_test=0  player_trace=0  repel_prompt_test=0
SoulSilver carry-overs with no Platinum effect yet:
  breed_tab=0  contest_helper=0  panel_live=0  panel_party=0  pg_extras=1  pg_find=0  pg_flytap=0  pg_kanto=0
  pokewalker=(see code)  roamer_sprites=0
