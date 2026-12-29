/* run 58 (PLATINUM3DS): following Pokemon, HGSS style, RENDER-ONLY.
   Not a MapObject: nothing is allocated in the map object manager, so it is never serialised into the save and can
   never be found by scripts (Cheryl/Mira/partner lookups use MapObjMan_* which cannot see it), and it has no
   collision. State lives in the port (P3DS_FolMem) so it survives the overlay reload around battles.
   Drawn as one textured quad right after BillboardLists_Draw() inside the same projection depth bias as the
   overworld sprites, through the normal G3 path -> g3soft/g3gpu -> stereo depth and wide view like every sprite.
   The texture is port-owned (followers.bin, see platform/g3soft.cpp folTex), selected by a magic TEXIMAGE address. */
#include <stdio.h>
#include "billboard.h"
#include "billboard_gfx_sequence.h"
#include "party.h"
#include "system.h"
#include "player_avatar.h"
#include "pokemon.h"
#include "system_flags.h"
#include "vars_flags.h"
#include "generated/movement_types.h"
#include "constants/player_avatar.h"
#include "bag.h"
#include "sound_playback.h"
#include "special_encounter.h"
#include "message.h"
#include "string_gf.h"
#include "constants/narc.h"
#include "map_header_data.h"
#include "overlay006/wild_encounters.h"
#include "pokemon_icon.h"
#include "trainer_info.h"
#include "daycare_save.h"
#include "item.h"
#include "pokeradar.h"
#include "map_header.h"
#include "field_overworld_state.h"
#include "rtc.h"
#include "special_encounter.h"
#include "map_header_util.h"
#include "overlay005/daycare.h"
#include "game_records.h"
#include "pokedex.h"
#include "trainer_info.h"
#include "constants/species.h"

extern int P3DS_FollowerCfg(void);
extern int P3DS_FollowerOpen(void);
extern int P3DS_FollowerSprite(int species, int form, int female);
extern int P3DS_FollowerLoad(int spr, int shiny);
extern unsigned char P3DS_FolMem[256];
extern int P3DS_FollowerSlotCfg(void);   /* run 61: 0 = lead, 1..6 = party slot (config follower_slot, never the save) */
extern int P3DS_FollowerTalkCfg(void);   /* run 61: follower_talk=1: A facing the follower shows a port overlay text box */
extern void P3DS_FolSay(const char *text, int ms);
extern void PSPNativeMemLog(const char *fmt, ...);

typedef struct P3DSFol {
    int valid;        /* 1 = follower placed on the trail */
    int map;          /* mapHeaderID the trail belongs to */
    int px, pz;       /* player tile at last update */
    VecFx32 ppos;     /* player position at last update */
    VecFx32 lpos;     /* player position when it last stood still on (px,pz) */
    int lx, lz;
    VecFx32 from, to; /* follower moves from -> to while the player's current step runs */
    VecFx32 cur;
    int steps;        /* tiles of the player's current step (1, 2 for a ledge) */
    int dir;          /* 0 up 1 down 2 left 3 right */
    int sprite, shiny, w, monKey, monCheck;
    unsigned anim;
    int moving;
    int taskSteps; /* tile changes while a field task/script runs */
    Pokemon *mon;  /* run 61: the party mon shown (refreshed with monCheck) */
    int talkPend, talkN; /* run 61 follower_talk */
    int species;   /* run 64 follower_gap / talk lines */
    int tileSteps, lastFind, finds; /* run 64 follower_items cooldown (port memory only) */
    int popT, hiddenFrames; /* run 64 follower_ballpop */
    int idleT; /* run 71 follower_idle */
} P3DSFol;
typedef char p3dsFolSizeChk[sizeof(P3DSFol) <= 256 ? 1 : -1];

extern int P3DS_CfgInt(const char *, int);
static int p3dsFolDbg(void) { static int v = -1; if (v < 0) v = P3DS_CfgInt("follower_debug", 0); return v; }
static int p3dsFolBehind(void) { static int v = -1; if (v < 0) v = P3DS_CfgInt("follower_behind", 1) != 0; return v; }
/* run 61 follower_sidefix=1 (default): the HGSS NSBTX frame order is up 0-1, down 2-3, LEFT 4-5, RIGHT 6-7 (Pikachu /
   Girafarig previews: frames 4-5 face left). Run 58 drew frames 4-5 unmirrored for right and mirrored for left, so both
   side views faced backwards. 1 = frame dir*2 (+anim), no mirroring; 0 = old run-58 mapping. */
static int p3dsFolSideFix(void) { static int v = -1; if (v < 0) v = P3DS_CfgInt("follower_sidefix", 1) != 0; return v; }
static fx32 p3dsFolAbs(fx32 v) { return v < 0 ? -v : v; }
/* run 64 follower_gap=1 (default): the follower stands one tile behind, but a 64-px sprite (or a long/tall species) still
   reached over the player's head. Draw it pushed further away from the player along the follow direction: 64-px
   sprites: 32 px +4 (+8 when north of the player, where the sprite rises over the head), 64 px +8 (+12 north);
   big/tall species (Girafarig, Onix, Steelix, Wailord, Gyarados, Lapras, legendaries ...) +8 more (1 tile = 16 units).
   Render-only (the trail / logic position is unchanged); follower_behind depth order is kept. 0 = old placement. */
static int p3dsFolGap(void) { static int v = -1; if (v < 0) { v = P3DS_CfgInt("follower_gap", 1) != 0; PSPNativeMemLog("[FOL] follower_gap=%d", v); } return v; }
static int p3dsFolBig(int sp) {
    static const short big[] = { 203, 95, 130, 131, 143, 149, 208, 248, 249, 250, 306, 319, 321, 334, 350, 373, 376, 382, 383, 384,
        389, 445, 450, 464, 473, 483, 484, 485, 486, 487, 493, 6, 3, 9, 68, 76, 112, 142, 144, 145, 146, 150, 230, 242, 245, 260, 330, 365, 381, 380, 409, 411, 426, 448, 466, 468, 472, 475, 477, 484 };
    for (unsigned i = 0; i < sizeof big / sizeof big[0]; i++) if (big[i] == sp) return 1;
    return 0; }

/* run 64 lid_sound: called from platform/main3ds.c on the game thread (overworld only) */
/* run 65: Poke Ball sounds. Close = recall (SEQ_SE_DP_SUIKOMU, decomp id SEQ_SE_DP_SLOT02_sseq_1 = 1797), open = send-out
   (SEQ_SE_DP_BOWA2, decomp id SEQ_SE_DP_SLOT01_sseq_1 = 1798, the battle send-out sound in battle_display.c). Both live in
   BANK_SE_BATTLE; if the SDK can't start them in the overworld (bank/wave arc not resident) fall back to the game's
   field ball sound SEQ_SE_DP_BOWA (BANK_BASIC, the Poke Center ball sound). SE players only: the BGM keeps playing. */
void P3DS_PlayLidSE(int open) {
    if (!Sound_PlayEffect(open ? SEQ_SE_DP_SLOT01_sseq_1 : SEQ_SE_DP_SLOT02_sseq_1)) Sound_PlayEffect(SEQ_SE_DP_BOWA_sseq); }
static void P3DS_FollowerHide(P3DSFol *f) { f->valid = 0; }

static int P3DS_FollowerMon(FieldSystem *fieldSystem, P3DSFol *f)
{
    if (--f->monCheck > 0 && f->w) return f->w;
    f->monCheck = 30;
    Party *party = SaveData_GetParty(fieldSystem->saveData);
    if (!party || Party_GetCurrentCount(party) < 1) return 0;
    /* run 61 follower_slot: 1..6 = that party slot; empty slot or an egg -> the lead (slot 0) */
    int slot = P3DS_FollowerSlotCfg(), cnt = Party_GetCurrentCount(party);
    Pokemon *mon = NULL;
    if (slot >= 1 && slot <= cnt) { mon = Party_GetPokemonBySlotIndex(party, slot - 1); if (mon && Pokemon_GetValue(mon, MON_DATA_IS_EGG, NULL)) mon = NULL; }
    if (!mon) mon = Party_GetPokemonBySlotIndex(party, 0);
    if (!mon || Pokemon_GetValue(mon, MON_DATA_IS_EGG, NULL)) return 0;
    f->mon = mon;
    f->species = Pokemon_GetValue(mon, MON_DATA_SPECIES, NULL);
    int species = Pokemon_GetValue(mon, MON_DATA_SPECIES, NULL), form = Pokemon_GetValue(mon, MON_DATA_FORM, NULL);
    int female = Pokemon_GetGender(mon) == 1, shiny = Pokemon_IsShiny(mon) ? 1 : 0;
    int key = species | form << 10 | female << 16 | shiny << 17 | (slot & 7) << 20;
    if (key == f->monKey && f->w) return f->w;
    int spr = P3DS_FollowerSprite(species, form, female);
    f->w = spr >= 0 ? P3DS_FollowerLoad(spr, shiny) : 0;
    f->monKey = key;
    PSPNativeMemLog("[FOL] lead species %d form %d female %d shiny %d -> sprite %d w %d", species, form, female, shiny, spr, f->w);
    return f->w;
}


/* run 61 follower_talk=1: A while standing still and facing the follower -> a short port-drawn text box
   (P3DS_FolSay, platform overlay on the top screen; nothing in the game's message system, no script, no save data).
   Shown only if the game itself starts nothing for 2 frames after the press (hidden item, sign, ...); hidden at once
   when a field task/script starts or the player moves. */
static void P3DS_FolName(Pokemon *mon, char *o, int n)
{
    u16 b[16];
    int k = 0;
    memset(b, 0xFF, sizeof b);
    Pokemon_GetValue(mon, MON_DATA_NICKNAME, b);
    for (int i = 0; i < 11 && k < n - 1; i++) {
        u16 c = b[i];
        if (c == 0xFFFF) break;
        o[k++] = c >= 0x121 && c <= 0x12A ? '0' + (c - 0x121) : c >= 0x12B && c <= 0x144 ? 'A' + (c - 0x12B)
            : c >= 0x145 && c <= 0x15E ? 'a' + (c - 0x145) : c == 0x1DE ? ' ' : '-'; /* run 64: keep lower case (game font) */
    }
    o[k] = 0;
    if (!k) snprintf(o, n, "Your Pokemon");
}
static void P3DS_FollowerTalk(FieldSystem *fieldSystem, P3DSFol *f, VecFx32 pos, int task)
{
    static const char *const lines[] = {
        /* run 64: mixed case (drawn in the game's font; the port-font fallback upper-cases) */
        "%s is happy to be with you!", "%s is looking around curiously.", "%s stretched and gave a big yawn.",
        "%s gave you a cheerful look!", "%s is stepping along to a happy rhythm.", "%s seems to be enjoying the walk.",
        "%s is sniffing the air. Something smells nice?", "%s nuzzled up to you.",
    };
    if (!P3DS_FollowerTalkCfg()) return;
    if (task || f->moving) { if (f->talkPend || f->talkN) P3DS_FolSay("", 0); f->talkPend = 0; f->talkN = 0; return; }
    if (f->talkPend) {
        if (--f->talkPend == 0 && f->mon) {
            char nm[16], t[128];
            P3DS_FolName(f->mon, nm, sizeof nm);
            static unsigned rng = 0x2468ACE1u; rng ^= f->anim * 2654435761u + (unsigned)f->talkN * 40503u; rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
            /* run 64 follower_area_talk=1 (default): lines by area / weather / time of day / species / type (platform
               p3ds_foltalk.c table); 0 = the run 61 generic lines */
            static int areaCfg = -1; if (areaCfg < 0) { areaCfg = P3DS_CfgInt("follower_area_talk", 1) != 0; PSPNativeMemLog("[FOL] follower_area_talk=%d", areaCfg); }
            int map = fieldSystem->location->mapHeaderID, weather = FieldOverworldState_GetWeather(SaveData_GetFieldOverworldState(fieldSystem->saveData));
            if (areaCfg) {
                extern int P3DS_FolLine(char *, int, const char *, int, int, int, int, int, int, int, int, unsigned);
                P3DS_FolLine(t, sizeof t, nm, map, MapHeader_IsCave(map), MapHeader_IsOutdoors(map), weather, GetTimeOfDay(),
                    Pokemon_GetValue(f->mon, MON_DATA_TYPE_1, NULL), Pokemon_GetValue(f->mon, MON_DATA_TYPE_2, NULL), f->species, rng);
            } else snprintf(t, sizeof t, lines[(f->anim / 7 + f->talkN * 3) % (int)(sizeof lines / sizeof lines[0])], nm);
            f->talkN++;
            /* run 71 follower_friend_talk=1 (default): HGSS-style mood. Friendship (read only) picks an emote bubble
               (HGSS fuki art from emotes.bin, drawn by the platform) and, 1 talk in 3, a friendship line instead of
               the area line. Weather (snow/rain) -> sweat/shiver bubble. Nothing is written to the Pokemon or save. */
            { static int ft = -1; if (ft < 0) { ft = P3DS_CfgInt("follower_friend_talk", 1) != 0; PSPNativeMemLog("[FOL] follower_friend_talk=%d", ft); }
              static int em = -1; if (em < 0) { em = P3DS_CfgInt("follower_emotes", 1) != 0; PSPNativeMemLog("[FOL] follower_emotes=%d", em); }
              int fr = Pokemon_GetValue(f->mon, MON_DATA_FRIENDSHIP, NULL), outdoor = MapHeader_IsOutdoors(map);
              int cold = outdoor && ((weather >= 5 && weather <= 7) || weather == 11), wet = outdoor && weather >= 2 && weather <= 4;
              if (ft && (rng >> 20) % 3 == 0) {
                  static const char *const hi[] = { "%s is gazing at you lovingly!", "%s nuzzled up to you. It really loves you!", "%s is overjoyed to be at your side!" };
                  static const char *const mid[] = { "%s is happy to be with you!", "%s gave you a cheerful look!", "%s is stepping along to a happy rhythm." };
                  static const char *const lo[] = { "%s is looking around curiously.", "%s glanced at you.", "%s is minding its own business." };
                  static const char *const vlo[] = { "%s doesn't seem to be paying attention...", "%s turned away from you.", "%s seems a little distant..." };
                  const char *const *L = fr >= 220 ? hi : fr >= 150 ? mid : fr >= 70 ? lo : vlo;
                  if (cold && (rng >> 24) & 1) snprintf(t, sizeof t, "%s is shivering in the cold...", nm);
                  else snprintf(t, sizeof t, L[(rng >> 9) % 3], nm); }
              if (em) { /* emotes.bin order: 0 heart 1 note 2 ! 3 ? 4 sweat 5 ... 6 idea 7 troubled 8 poison 9..13 faces */
                  int e = fr >= 220 ? ((rng >> 5) & 1 ? 0 : 9) : fr >= 150 ? ((rng >> 5) & 1 ? 1 : 10) : fr >= 70 ? ((rng >> 5) % 3 == 0 ? 3 : (rng >> 5) % 3 == 1 ? 2 : 6) : ((rng >> 5) & 1 ? 5 : 7);
                  if (cold || wet) e = (rng >> 6) & 1 ? 4 : e;
                  { int st = Pokemon_GetValue(f->mon, MON_DATA_STATUS, NULL); if (st & 0x88) e = 8; } /* poisoned / toxic */
                  extern void P3DS_FolEmote(int, int); P3DS_FolEmote(e, 3000); } }
            /* run 64 follower_cry=1 (default): the species' cry through the game's own Pokemon_PlayCry (species + form,
               the same call the summary screen / scripts use; the sound system ducks and restores the music itself) */
            { static int cry = -1; if (cry < 0) { cry = P3DS_CfgInt("follower_cry", 1) != 0; PSPNativeMemLog("[FOL] follower_cry=%d", cry); }
              if (cry) { Pokemon_PlayCry(f->mon); PSPNativeMemLog("[FOL] cry species %d form %d", f->species, Pokemon_GetValue(f->mon, MON_DATA_FORM, NULL)); } }
            /* run 64 follower_items=1 (default 0): sometimes the follower finds a common item. Added ONLY through the
               game's own Bag_TryAddItem on the save's bag (the same call as the script command additem / hidden items /
               berry picking), so the save stays a normal Platinum save. Cooldown: 120 player steps since the last find
               (port memory, not saved), then a 1 in 3 chance per talk. Full bag -> nothing is found. */
            { static int it = -1; if (it < 0) { it = P3DS_CfgInt("follower_items", 0) != 0; PSPNativeMemLog("[FOL] follower_items=%d", it); }
              static const struct { u16 id; const char *nm; } pool[] = { { 17, "a Potion" }, { 18, "an Antidote" }, { 22, "a Paralyze Heal" },
                  { 21, "an Awakening" }, { 4, "a Pok\xe9 Ball" }, { 3, "a Great Ball" }, { 26, "a Super Potion" }, { 78, "an Escape Rope" },
                  { 79, "a Repel" }, { 155, "an Oran Berry" }, { 151, "a Pecha Berry" }, { 149, "a Cheri Berry" }, { 94, "some Honey" } };
              int force = P3DS_CfgInt("follower_items_test", 0); /* debug: 1 = no cooldown/chance (emu tests) */
              if (it && (force || (f->tileSteps - f->lastFind >= 120 && (rng >> 8) % 3 == 0))) {
                  int k = (int)((rng >> 12) % (sizeof pool / sizeof pool[0]));
                  if (Bag_TryAddItem(SaveData_GetBag(fieldSystem->saveData), pool[k].id, 1, HEAP_ID_FIELD1)) {
                      f->lastFind = f->tileSteps; f->finds++;
                      snprintf(t, sizeof t, "%s found %s! You put it in your Bag.", nm, pool[k].nm);
                      PSPNativeMemLog("[FOL] item: %s found item %d via Bag_TryAddItem (find #%d, step %d)", nm, pool[k].id, f->finds, f->tileSteps);
                  } else PSPNativeMemLog("[FOL] item: bag full for item %d, nothing found", pool[k].id);
              } }
            P3DS_FolSay(t, 3200);
            PSPNativeMemLog("[FOL] talk (map %d weather %d): %s", map, weather, t);
        }
        return;
    }
    if (!(gSystem.pressedKeys & PAD_BUTTON_A)) return;
    fx32 dx = f->cur.x - pos.x, dz = f->cur.z - pos.z;
    int d = PlayerAvatar_GetFacingDir(fieldSystem->playerAvatar), want;
    if (p3dsFolAbs(dx) > 20 * FX32_ONE || p3dsFolAbs(dz) > 20 * FX32_ONE || (p3dsFolAbs(dx) < 8 * FX32_ONE && p3dsFolAbs(dz) < 8 * FX32_ONE)) return;
    want = p3dsFolAbs(dx) >= p3dsFolAbs(dz) ? (dx < 0 ? 2 : 3) : (dz < 0 ? 0 : 1);
    if (d != want) return;
    f->talkPend = 2;
}

/* run 64 Map tab (settings app): snapshot of the current map's wild Pokemon from the game's own encounter data
   (MapHeaderData_GetWildEncounters) and species names from the ROM's message bank, taken on the game thread when the
   map header changes. Base tables only (no swarm / time-of-day / radar swaps). Read only. */
static void p3dsCcToLatin(const charcode_t *c, char *o, int n)
{
    int k = 0;
    for (int i = 0; c[i] != 0xFFFF && i < 24 && k < n - 1; i++) {
        unsigned v = c[i]; char ch = 0;
        if (v >= 0x121 && v <= 0x12A) ch = '0' + (v - 0x121); else if (v >= 0x12B && v <= 0x144) ch = 'A' + (v - 0x12B);
        else if (v >= 0x145 && v <= 0x15E) ch = 'a' + (v - 0x145); else if (v == 0x1DE) ch = ' '; else if (v == 0x188) ch = (char)0xE9;
        else if (v == 0x1AE) ch = '.'; else if (v == 0x1BE) ch = '-'; else if (v == 0x1B3) ch = 39;
        if (ch >= 'A' && ch <= 'Z' && k > 0 && ((o[k - 1] >= 'A' && o[k - 1] <= 'Z') || (o[k - 1] >= 'a' && o[k - 1] <= 'z'))) ch += 32; /* SHELLOS -> Shellos */
        if (ch) o[k++] = ch;
    }
    o[k] = 0;
}
static void p3dsMapSnap(FieldSystem *fieldSystem)
{
    /* run 65 Map tab grid: per section (grass for the current time of day, surf, old / good / super rod) every species
       with its level range and encounter chance = sum of its slots' rates (the game's slot tables), plus its party
       icon read from the ROM (pl_poke_icon.narc via the game's own icon index functions). Built once per map while
       the player stands still; nothing is written to the game. */
    typedef struct { unsigned short species; unsigned char lo, hi, pct, sec; } Ent;
    extern volatile int P3DS_MapId, P3DS_MapEntN, P3DS_MapTod; extern Ent P3DS_MapEnt[48]; extern int P3DS_MapIconMem[48], P3DS_MapIconPal[48], P3DS_MapIconPalFile; extern volatile int P3DS_MapGen;
    static int last = -1, still, sx = -1, sz = -1, lastTod = -1, lastMix = -1; extern int P3DS_WildMixCfg(void); extern void P3DS_WildMixList(FieldSystem *, const WildEncounters *, int, int, u16 *); const int mix = P3DS_WildMixCfg(); /* SoulSilver 0321 wild_mix */
    if (!fieldSystem->location || !fieldSystem->playerAvatar) return;
    const int tod = GetTimeOfDay() >= 3 ? 1 : 0;
    if (fieldSystem->location->mapHeaderID == last && tod == lastTod && mix == lastMix) return;
    { MapObject *pl = PlayerAvatar_GetMapObject(fieldSystem->playerAvatar); if (!pl) return; int x = MapObject_GetX(pl), z = MapObject_GetZ(pl);
      if (x != sx || z != sz || FieldSystem_IsRunningTask(fieldSystem)) { sx = x; sz = z; still = 0; return; } if (++still < 30) return; }
    last = fieldSystem->location->mapHeaderID; lastTod = tod; lastMix = mix;
    u64 t0 = OS_GetTick();
    static const u8 kGrass[12] = { 20, 20, 10, 10, 10, 10, 5, 5, 4, 4, 1, 1 }, kSurf[5] = { 60, 30, 5, 4, 1 }, kRod[5] = { 40, 40, 15, 4, 1 };
    int n = 0;
    const WildEncounters *w = MapHeaderData_GetWildEncounters(fieldSystem);
    if (w) for (int sec = 0; sec < 5; sec++) {
        const WaterEncounters *we = sec == 1 ? &w->surfEncounters : sec == 2 ? &w->oldRodEncounters : sec == 3 ? &w->goodRodEncounters : sec == 4 ? &w->superRodEncounters : NULL;
        int rate = sec == 0 ? w->grassEncounters.encounterRate : we->encounterRate; if (!rate) continue;
        const int cnt = sec == 0 ? MAX_GRASS_ENCOUNTERS : MAX_WATER_ENCOUNTERS; const int first = n;
        u16 mx[12]; P3DS_WildMixList(fieldSystem, w, sec, tod, mx);
        for (int i = 0; i < cnt; i++) {
            int sp, lo, hi, pc;
            if (sec == 0) { sp = w->grassEncounters.encounters[i].species; lo = hi = w->grassEncounters.encounters[i].level; pc = i < 12 ? kGrass[i] : 0;
                if (i == 2 || i == 3) { int t = tod ? w->nightEncounters[i - 2] : w->dayEncounters[i - 2]; if (t) sp = t; } }
            else { sp = we->encounters[i].species; lo = we->encounters[i].minLevel; hi = we->encounters[i].maxLevel; pc = sec <= 2 ? kSurf[i] : kRod[i]; }
            if (mx[i]) sp = mx[i]; /* 0321 */
            sp &= 0x7FF; if (!sp || !pc) continue;
            int j; for (j = first; j < n; j++) if (P3DS_MapEnt[j].species == sp) break;
            if (j == n) { if (n == 48) continue; P3DS_MapEnt[n].species = sp; P3DS_MapEnt[n].lo = lo; P3DS_MapEnt[n].hi = hi; P3DS_MapEnt[n].pct = pc; P3DS_MapEnt[n].sec = sec; n++; }
            else { if (lo < P3DS_MapEnt[j].lo) P3DS_MapEnt[j].lo = lo; if (hi > P3DS_MapEnt[j].hi) P3DS_MapEnt[j].hi = hi; P3DS_MapEnt[j].pct += pc; }
        }
        /* highest chance first within the section */
        for (int a = first; a < n; a++) for (int b = a + 1; b < n; b++) if (P3DS_MapEnt[b].pct > P3DS_MapEnt[a].pct) { Ent t = P3DS_MapEnt[a]; P3DS_MapEnt[a] = P3DS_MapEnt[b]; P3DS_MapEnt[b] = t; }
    }
    /* icons are only looked up here (cheap); the ROM read happens in the settings app (game paused) on first view */
    for (int k = 0; k < n; k++) { P3DS_MapIconMem[k] = PokeIconSpriteIndex(P3DS_MapEnt[k].species, 0, 0); P3DS_MapIconPal[k] = PokeIconPaletteIndex(P3DS_MapEnt[k].species, 0, 0); }
    P3DS_MapIconPalFile = PokeIconPalettesFileIndex(); P3DS_MapGen++;
    P3DS_MapTod = tod; P3DS_MapEntN = n; P3DS_MapId = last;
    PSPNativeMemLog("[MAP] snapshot map %d (%s): %d entries, %u us", last, tod ? "night" : "day", n, (unsigned)(OS_TicksToMicroSeconds(OS_GetTick() - t0)));
}
/* run 119 shiny_suite: what the hunt panel shows from the game, read with the game's own functions (read only, nothing
   written), every 30 field frames: shiny Pokemon in the party (Eggs not counted, so an Egg's shininess stays a surprise),
   the Poke Radar chain, and whether the two Day Care parents have different languages (Masuda method). */
static void P3DS_HuntGameFrame(FieldSystem *fieldSystem)
{
    extern int P3DS_HuntOn(void); extern volatile int P3DS_HuntGame[5]; static unsigned ht;
    if (!fieldSystem || !fieldSystem->saveData || ++ht % 30 || !P3DS_HuntOn()) return;
    Party *party = SaveData_GetParty(fieldSystem->saveData); int n = party ? Party_GetCurrentCount(party) : 0, sh = 0;
    for (int i = 0; i < n; i++) { Pokemon *m = Party_GetPokemonBySlotIndex(party, i);
        if (!Pokemon_GetValue(m, MON_DATA_IS_EGG, NULL) && Pokemon_IsShiny(m)) sh++; }
    Daycare *dc = SaveData_GetDaycare(fieldSystem->saveData); int dcs = 0;
    if (dc && BoxPokemon_GetValue(DaycareMon_GetBoxMon(Daycare_GetDaycareMon(dc, 0)), MON_DATA_SPECIES, NULL)
        && BoxPokemon_GetValue(DaycareMon_GetBoxMon(Daycare_GetDaycareMon(dc, 1)), MON_DATA_SPECIES, NULL))
        dcs = Daycare_AreParentLanguagesDifferent(dc) ? 2 : 1;
    P3DS_HuntGame[1] = sh; P3DS_HuntGame[2] = n; P3DS_HuntGame[3] = fieldSystem->chain ? GetChainCount(fieldSystem) : 0; P3DS_HuntGame[4] = dcs; P3DS_HuntGame[0] = 1;
}
/* ---- SoulSilver ambient weather + seasonal trees (0248/0261/0268/0280), Platinum version (2026-11-25) ----
   Seasons change every real week (spring, summer, autumn, winter, then again). ambient_weather=1: outdoor towns and routes
   whose own weather is clear get showers (and snow in winter, more often in the northern highlands) from one roll per area
   and three-hour window, so neighbouring maps share a front. Only the picture: the saved weather is never written, so
   battles, moves and scripts see the game's own weather. seasonal_trees=1: the common outdoor tree canopies are tinted
   for the season when an area loads (blossom in spring, orange in autumn, frost in winter). */
#include "overlay005/ov5_021D5EB8.h"
#include "field_overworld_state.h"
#include "constants/overworld_weather.h"
static int p3dsSeasonDay(int *hour)
{
    RTCDate date; RTCTime time; GetCurrentDateTime(&date, &time);
    static const u16 cum[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    const int y = (int)date.year, m = date.month >= 1 && date.month <= 12 ? (int)date.month : 1;
    int d = y * 365 + (y + 3) / 4 + cum[m - 1] + (int)date.day - 1 + (m > 2 && (y % 4) == 0 ? 1 : 0);
    if (hour) *hour = (int)time.hour;
    return d < 0 ? 0 : d;
}
static int p3dsSeason(int day) { return (day / 7) % 4; } /* 0 spring, 1 summer, 2 autumn, 3 winter */
static int p3dsSeasonHighland(int map)
{
    return map == MAP_HEADER_ROUTE_210_NORTH || map == MAP_HEADER_ROUTE_211_EAST || map == MAP_HEADER_CELESTIC_TOWN;
}
static int p3dsAmbientOutdoor(int map)
{
    return MapHeader_IsOnMainMatrix(map) && !MapHeader_IsCave(map) && !MapHeader_IsBuilding(map);
}
static int p3dsAmbientForecast(int map)
{
    int hour; const int day = p3dsSeasonDay(&hour);
    if (!p3dsAmbientOutdoor(map)) return OVERWORLD_WEATHER_CLEAR;
    u32 roll = (u32)(day * 8 + hour / 3) ^ ((u32)MapHeader_GetMapLabelTextID(map) * 0x9e3779b9u);
    roll ^= roll >> 16; roll *= 0x7feb352du; roll ^= roll >> 15; roll *= 0x846ca68bu; roll ^= roll >> 16; roll %= 100;
    switch (p3dsSeason(day)) {
    case 0: return roll < 25 ? OVERWORLD_WEATHER_RAINING : OVERWORLD_WEATHER_CLEAR;
    case 1: return roll < 12 ? OVERWORLD_WEATHER_RAINING : OVERWORLD_WEATHER_CLEAR;
    case 2: return roll >= 12 && roll < 20 ? OVERWORLD_WEATHER_RAINING : OVERWORLD_WEATHER_CLEAR;
    default: if (roll < (u32)(p3dsSeasonHighland(map) ? 26 : 8)) return OVERWORLD_WEATHER_SNOWING;
        return roll < 18 ? OVERWORLD_WEATHER_RAINING : OVERWORLD_WEATHER_CLEAR;
    }
}
/* the weather the field shows: the saved one, or the forecast when the saved one is clear (fieldmap.c weather calls) */
int P3DS_AmbientRenderWeather(FieldSystem *fieldSystem, int native)
{
    if (native != OVERWORLD_WEATHER_CLEAR || !P3DS_CfgInt("ambient_weather", 0) || !fieldSystem || !fieldSystem->location) return native;
    const int w = p3dsAmbientForecast(fieldSystem->location->mapHeaderID);
    if (w != OVERWORLD_WEATHER_CLEAR) PSPNativeMemLog("[WEATHER] map %d shows ambient %d", fieldSystem->location->mapHeaderID, w);
    return w;
}
/* every second in the field: a new three-hour window or the setting changing updates the picture */
static void P3DS_AmbientWeatherFrame(FieldSystem *fieldSystem)
{
    static int t, shown = -1, lastMap = -1, lastSeason = -1;
    if (!fieldSystem || !fieldSystem->location || !fieldSystem->unk_04 || !fieldSystem->unk_04->unk_0C || FieldSystem_IsRunningTask(fieldSystem)) return;
    if (++t % 60) return;
    const int map = fieldSystem->location->mapHeaderID;
    const int native = FieldOverworldState_GetWeather(SaveData_GetFieldOverworldState(fieldSystem->saveData));
    if (map != lastMap) { lastMap = map; shown = -1; }
    { const int s = p3dsSeason(p3dsSeasonDay(NULL)); if (s != lastSeason) { static const char *const nm[4] = { "spring", "summer", "autumn", "winter" }; PSPNativeMemLog("[WEATHER] season %s", nm[s]); lastSeason = s; } }
    if (native != OVERWORLD_WEATHER_CLEAR) { shown = -1; return; }
    const int want = P3DS_CfgInt("ambient_weather", 0) ? p3dsAmbientForecast(map) : OVERWORLD_WEATHER_CLEAR;
    if (shown < 0) { shown = (int)ov5_021D5FE0(fieldSystem->unk_04->unk_0C); }
    if (want != shown) { ov5_021D5F7C(fieldSystem->unk_04->unk_0C, want); PSPNativeMemLog("[WEATHER] map %d ambient %d -> %d", map, shown, want); shown = want; }
}
/* seasonal_trees: called by AreaDataManager_Load before the area's map textures go to VRAM */
void P3DS_SeasonTreePalette(NNSG3dResTex *tex)
{
    if (!tex || !tex->plttInfo.ofsDict || !P3DS_CfgInt("seasonal_trees", 0)) return;
    const int season = p3dsSeason(p3dsSeasonDay(NULL));
    if (season == 1) return; /* summer: the game's own colours */
    const NNSG3dResDict *dict = (const NNSG3dResDict *)((const u8 *)tex + tex->plttInfo.ofsDict);
    int done = 0;
    for (u32 i = 0; i < dict->numEntry; i++) {
        const NNSG3dResName *name = NNS_G3dGetPlttNameByIdx(tex, i);
        const char *n = name->name;
        if (strncmp(n, "tree01", 6) && strncmp(n, "tree2_", 6) && strncmp(n, "tree3_", 6) && strncmp(n, "conttree", 8) && strncmp(n, "g1_tree", 7)) continue;
        const NNSG3dResDictPlttData *e = NNS_G3dGetPlttDataByIdx(tex, i);
        GXRgb *c = (GXRgb *)((u8 *)tex + tex->plttInfo.ofsPlttData + ((u32)e->offset << 3));
        for (int k = 1; k < 16; k++) { /* leaves only: clearly green colours (trunks and outlines are brown or grey) */
            const int r = c[k] & 31, g = (c[k] >> 5) & 31, b = (c[k] >> 10) & 31;
            if (g < r + 2 || g < b + 2) continue;
            if (season == 0) c[k] = GX_RGB((3 * r + 31) / 4, (4 * g + 31) / 5, 3 * b / 4);
            else if (season == 2) c[k] = GX_RGB((4 * g + 31) / 5, 2 * g / 3, b / 3);
            else c[k] = GX_RGB((r + 31) / 2, (g + 31) / 2, (b + 31) / 2);
        }
        done++;
    }
    if (done) PSPNativeMemLog("[WEATHER] %d tree palette(s) tinted for season %d", done, season);
}

/* SoulSilver 0145/0213 achievements data, Platinum version: every 2 s in the field (not during a task) the badges, Pokedex
   milestones, Hall of Fame / Battle Frontier records and the game's record counters go to the platform (achievements.c).
   Read only; nothing is written to the save. */
static void P3DS_AchFieldFrame(FieldSystem *fieldSystem)
{
    extern void P3DS_AchPublish(int badges, int clear, int red);
    extern void P3DS_AchStats(const unsigned short *idx, const unsigned *val, int n);
    static unsigned t;
    if (!fieldSystem || !fieldSystem->saveData || FieldSystem_IsRunningTask(fieldSystem) || ++t % 120) return;
    TrainerInfo *ti = SaveData_GetTrainerInfo(fieldSystem->saveData);
    Pokedex *dex = SaveData_GetPokedex(fieldSystem->saveData);
    GameRecords *gr = SaveData_GetGameRecords(fieldSystem->saveData);
    int badges = 0;
    for (int i = 0; i < 8; i++) if (TrainerInfo_HasBadge(ti, i)) badges |= 1 << i;
    if (Pokedex_IsNationalDexObtained(dex)) badges |= 1 << 8;
    if (Pokedex_CountCaught_Local(dex) >= 50) badges |= 1 << 9;
    if (Pokedex_CountCaught_Local(dex) >= 150) badges |= 1 << 10;
    if (Pokedex_LocalDexCompleted(dex)) badges |= 1 << 11;
    if (Pokedex_CountCaught_National(dex) >= 300) badges |= 1 << 12;
    if (Pokedex_NationalDexCompleted(dex)) badges |= 1 << 13;
    if (GameRecords_GetRecordValue(gr, 58 /* RECORD_TIMES_STARTED_BATTLE_FRONTIER_CHALLENGE */) >= 1) badges |= 1 << 14;
    if (GameRecords_GetRecordValue(gr, 73 /* RECORD_TIMES_ENTERED_HALL_OF_FAME */) >= 5) badges |= 1 << 15;
    P3DS_AchPublish(badges, SystemFlag_CheckGameCompleted(SaveData_GetVarsFlags(fieldSystem->saveData)) ? 1 : 0,
        Pokedex_HasCaughtSpecies(dex, SPECIES_GIRATINA) ? 1 : 0);
    static const unsigned short sIdx[] = { 0, 4, 7, 8, 9, 10, 11, 12, 19, 24, 29, 40, 45, 49, 76, 78, 79, 92, 93, 94, 114, 115, 116, 117 };
    unsigned val[sizeof sIdx / sizeof sIdx[0]];
    for (unsigned i = 0; i < sizeof sIdx / sizeof sIdx[0]; i++) val[i] = GameRecords_GetRecordValue(gr, sIdx[i]);
    P3DS_AchStats(sIdx, val, (int)(sizeof sIdx / sizeof sIdx[0]));
}

/* SoulSilver 0312 daily and weekly tasks, Platinum version (daily_tasks, default OFF): every 2 s in the field (not during a task)
   the game's record counters, the badge count, the Sinnoh route number and the last wild foe go to the platform (tasks.c), which
   keeps progress in its own sidecar tasks.txt. The only thing added to the save is a finished task's reward item, with the game's
   own Bag_TryAddItem on the in-memory bag (as follower_items does); a full bag keeps the reward waiting for the next try. */
static int p3dsRouteNo(int map)
{
    static const struct { short map, route; } kR[] = {
        { MAP_HEADER_ROUTE_201, 201 }, { MAP_HEADER_ROUTE_202, 202 }, { MAP_HEADER_ROUTE_203, 203 }, { MAP_HEADER_ROUTE_204_SOUTH, 204 },
        { MAP_HEADER_ROUTE_204_NORTH, 204 }, { MAP_HEADER_ROUTE_205_SOUTH, 205 }, { MAP_HEADER_ROUTE_205_NORTH, 205 }, { MAP_HEADER_ROUTE_206, 206 },
        { MAP_HEADER_ROUTE_207, 207 }, { MAP_HEADER_ROUTE_208, 208 }, { MAP_HEADER_ROUTE_209, 209 }, { MAP_HEADER_ROUTE_210_SOUTH, 210 },
        { MAP_HEADER_ROUTE_210_NORTH, 210 }, { MAP_HEADER_ROUTE_211_WEST, 211 }, { MAP_HEADER_ROUTE_211_EAST, 211 }, { MAP_HEADER_ROUTE_212_NORTH, 212 },
        { MAP_HEADER_ROUTE_212_SOUTH, 212 }, { MAP_HEADER_ROUTE_213, 213 }, { MAP_HEADER_ROUTE_214, 214 }, { MAP_HEADER_ROUTE_215, 215 },
        { MAP_HEADER_ROUTE_216, 216 }, { MAP_HEADER_ROUTE_217, 217 }, { MAP_HEADER_ROUTE_218, 218 }, { MAP_HEADER_ROUTE_219, 219 },
        { MAP_HEADER_ROUTE_220, 220 }, { MAP_HEADER_ROUTE_221, 221 }, { MAP_HEADER_ROUTE_222, 222 }, { MAP_HEADER_ROUTE_223, 223 },
    };
    for (unsigned i = 0; i < sizeof kR / sizeof kR[0]; i++) if (kR[i].map == map) return kR[i].route;
    return 0;
}
static void P3DS_TaskFieldFrame(FieldSystem *fieldSystem)
{
    extern int P3DS_TasksOn(void);
    extern void P3DS_TaskStep(const unsigned *v, int n, int sp, int t1, int t2, int route, int badges);
    extern int P3DS_TaskPending(int *item, int *qty);
    extern void P3DS_TaskGranted(int ok);
    extern int P3DS_TaskItemId(int idx);
    extern volatile int P3DS_CatchInfo[20];
    static unsigned t;
    if (!fieldSystem || !fieldSystem->saveData || !fieldSystem->location || FieldSystem_IsRunningTask(fieldSystem) || ++t % 120 || !P3DS_TasksOn()) return;
    TrainerInfo *ti = SaveData_GetTrainerInfo(fieldSystem->saveData);
    GameRecords *gr = SaveData_GetGameRecords(fieldSystem->saveData);
    int badges = 0;
    for (int i = 0; i < 8; i++) if (TrainerInfo_HasBadge(ti, i)) badges++;
    /* same order as SoulSilver's GameStats list; Platinum has no Bicycle step record (slot 1 stays 0, tasks.c never offers it) */
    static const signed char kRec[8] = { 0 /* steps */, -1, 4 /* berries planted */, 7 /* wild battles */, 8 /* trainer battles */,
        9 /* caught */, 10 /* fish caught */, 11 /* eggs hatched */ };
    unsigned v[8];
    for (int i = 0; i < 8; i++) v[i] = kRec[i] < 0 ? 0 : GameRecords_GetRecordValue(gr, kRec[i]);
    const int sp = P3DS_CatchInfo[1];
    const int ok = sp > 0 && sp <= NATIONAL_DEX_COUNT;
    P3DS_TaskStep(v, 8, ok ? sp : 0, ok ? (int)SpeciesData_GetSpeciesValue(sp, SPECIES_DATA_TYPE_1) : -1,
        ok ? (int)SpeciesData_GetSpeciesValue(sp, SPECIES_DATA_TYPE_2) : -1, p3dsRouteNo(fieldSystem->location->mapHeaderID), badges);
    int item, qty;
    if (P3DS_TaskPending(&item, &qty)) {
        const int id = P3DS_TaskItemId(item);
        P3DS_TaskGranted(id > 0 && Bag_TryAddItem(SaveData_GetBag(fieldSystem->saveData), id, qty, HEAP_ID_FIELD1) ? 1 : 0);
    }
}

/* SoulSilver 0120 roamer + Day-Care tracker, Platinum version (tracker=1): every 2 s in the field the roaming Pokemon (Mesprit,
   Cresselia, the legendary birds ...) with their level, HP and current place, and the Day-Care pair, egg chance and egg go to the
   platform (tracker.c; settings app page "Roamers & Day Care"). Read only. */
char P3DS_TrkPlace[6][24]; /* one per roamer slot (Platinum ROAMING_SLOT_MAX = 6; tracker.h P3DS_TRK_ROAMERS) */
static void P3DS_TrkFieldFrame(FieldSystem *fieldSystem)
{
    extern int P3DS_TrkOn(void);
    extern void P3DS_TrkPublish(const int *r, const int *d);
    static unsigned t; static int lastMap[6] = { -1, -1, -1, -1, -1, -1 };
    if (!fieldSystem || !fieldSystem->saveData || FieldSystem_IsRunningTask(fieldSystem) || ++t % 120 || !P3DS_TrkOn()) return;
    SpecialEncounter *se = SaveData_GetSpecialEncounters(fieldSystem->saveData);
    int r[6 * 6], d[7], k = 0;
    memset(r, 0, sizeof r);
    for (int i = 0; i < 6 && k < 6; i++) {
        if (!SpecialEncounter_IsRoamerActive(se, (u8)i)) continue;
        Roamer *m = SpecialEncounter_GetRoamer(se, (u8)i);
        const int map = (int)Roamer_GetData(m, ROAMER_DATA_MAP_ID);
        r[k * 6 + 0] = 1;
        r[k * 6 + 1] = (int)Roamer_GetData(m, ROAMER_DATA_SPECIES);
        r[k * 6 + 2] = (int)Roamer_GetData(m, ROAMER_DATA_LEVEL);
        r[k * 6 + 3] = (int)Roamer_GetData(m, ROAMER_DATA_CURRENT_HP);
        r[k * 6 + 4] = map;
        r[k * 6 + 5] = -1;
        if (map != lastMap[k]) {
            String *str = String_Init(64, HEAP_ID_FIELD2);
            if (str) { charcode_t cc[32]; MapHeader_LoadName(map, HEAP_ID_FIELD2, str); String_ToChars(str, cc, 32); cc[31] = 0xFFFF; p3dsCcToLatin(cc, P3DS_TrkPlace[k], 24); String_Free(str); }
            lastMap[k] = map;
        }
        k++;
    }
    Daycare *dc = SaveData_GetDaycare(fieldSystem->saveData);
    int sp[2] = { 0, 0 }, n = 0;
    for (int i = 0; i < 2; i++) {
        BoxPokemon *bp = DaycareMon_GetBoxMon(Daycare_GetDaycareMon(dc, i));
        const int s = (int)BoxPokemon_GetValue(bp, MON_DATA_SPECIES, NULL);
        if (s) { sp[i] = s; n++; }
    }
    static const int kCompat[4] = { 70, 50, 20, 0 };
    d[0] = n; d[1] = sp[0]; d[2] = sp[1];
    d[3] = n == 2 ? kCompat[Daycare_GetCompatibilityLevel(dc) & 3] : 0;
    d[4] = n == 2 && Daycare_AreParentLanguagesDifferent(dc) ? 1 : 0;
    d[5] = Daycare_HasEgg(dc) ? 1 : 0;
    d[6] = n == 2 && !d[5] ? (255 - (Daycare_GetStepCounter(dc) & 255)) & 255 : -1;
    P3DS_TrkPublish(r, d);
}

/* SoulSilver 0309-0311 "town_life" (ported 2026-12-14, default 0): 0 OFF, 1 ALL, 2 SHOPS only (Poke Marts closed 22:00-04:00),
   3 PARTNER only (the follower's moods), 4 FESTIVALS only (holiday and weekend festivals: a toast, guests, confetti, fireworks).
   Clock reading and pictures only: nothing is saved. Read again every few seconds so the settings app changes it live. */
static int p3dsTownLife(int part)
{
    static int v = -1; static unsigned t;
    if (v < 0 || ++t % 240 == 0) { const int n = P3DS_CfgInt("town_life", 0); if (n != v) PSPNativeMemLog("[TOWN] town_life=%d", n); v = n; }
    static const unsigned char kMask[5] = { 0, 7, 1, 2, 4 };
    return v > 0 && v < 5 && (kMask[v] & part) != 0;
}
/* the emotes drawn above a wild or the partner (see p3dsGlyph below) */
enum { P3DS_GL_NONE, P3DS_GL_BANG, P3DS_GL_QUESTION, P3DS_GL_ZZ, P3DS_GL_NOTES, P3DS_GL_SPARK, P3DS_GL_HEART, P3DS_GL_DOTS };
static void p3dsGlyph(int kind, fx16 hw, unsigned anim);
/* 0301/0310: the partner's reaction: an emote over its head for a while, a little hop, and a look at a tile (lookX < 0: none).
   Port memory only. */
static int p3dsFolGlyph, p3dsFolGlyphT, p3dsFolHop, p3dsFolLookX = -1, p3dsFolLookZ, p3dsFolLookT;
static void P3DS_FolReact(int glyph, int frames, int hop, int lookX, int lookZ)
{
    if (!P3DS_FollowerCfg()) return;
    if (glyph) { p3dsFolGlyph = glyph; p3dsFolGlyphT = frames; }
    if (hop) p3dsFolHop = 16;
    if (lookX >= 0) { p3dsFolLookX = lookX; p3dsFolLookZ = lookZ; p3dsFolLookT = frames > 60 ? frames : 60; }
}
/* 0310: how the partner feels about where it is, by its types, the weather, the time, the weekly season and the place.
   Returns the emote (0 = none); *hop = 1 when it is happy enough to hop. Same table as SoulSilver, Platinum's places. */
static int p3dsPartnerMood(FieldSystem *fieldSystem, P3DSFol *f, int still, unsigned rnd, int *hop)
{
    const int sp = f->species, map = fieldSystem->location->mapHeaderID;
    const int t1 = (int)SpeciesData_GetSpeciesValue(sp, SPECIES_DATA_TYPE_1), t2 = (int)SpeciesData_GetSpeciesValue(sp, SPECIES_DATA_TYPE_2);
#define P3DS_IS(t) (t1 == (t) || t2 == (t))
    const int weather = P3DS_AmbientRenderWeather(fieldSystem, FieldOverworldState_GetWeather(SaveData_GetFieldOverworldState(fieldSystem->saveData)));
    const int rain = weather == OVERWORLD_WEATHER_RAINING || weather == OVERWORLD_WEATHER_HEAVY_RAIN || weather == OVERWORLD_WEATHER_THUNDERSTORM;
    const int snow = weather >= OVERWORLD_WEATHER_SNOWING && weather <= OVERWORLD_WEATHER_BLIZZARD;
    const int tod = GetTimeOfDay(), night = tod == TIMEOFDAY_NIGHT || tod == TIMEOFDAY_LATE_NIGHT;
    const int friend = f->mon ? (int)Pokemon_GetValue(f->mon, MON_DATA_FRIENDSHIP, NULL) : 0;
    int like = 0, dislike = 0; *hop = 0;
    if (rain) { like = P3DS_IS(TYPE_WATER) || P3DS_IS(TYPE_GRASS) || P3DS_IS(TYPE_BUG); dislike = P3DS_IS(TYPE_FIRE) || P3DS_IS(TYPE_ROCK) || P3DS_IS(TYPE_GROUND); }
    else if (snow) { like = P3DS_IS(TYPE_ICE); dislike = P3DS_IS(TYPE_FIRE) || P3DS_IS(TYPE_GRASS) || P3DS_IS(TYPE_BUG); }
    else if (night) { like = P3DS_IS(TYPE_GHOST) || P3DS_IS(TYPE_DARK); if (!like && still && !P3DS_IS(TYPE_PSYCHIC)) return P3DS_GL_ZZ; }
    else { like = P3DS_IS(TYPE_FIRE) || P3DS_IS(TYPE_GRASS) || P3DS_IS(TYPE_BUG); dislike = P3DS_IS(TYPE_GHOST) || P3DS_IS(TYPE_ICE); }
    if (!like && !dislike) switch (p3dsSeason(p3dsSeasonDay(NULL))) { /* nothing about the weather: the season's mood */
        case 0: like = P3DS_IS(TYPE_GRASS) || P3DS_IS(TYPE_BUG); break;
        case 1: like = P3DS_IS(TYPE_WATER) || P3DS_IS(TYPE_FIRE); break;
        case 2: like = P3DS_IS(TYPE_NORMAL) || P3DS_IS(TYPE_GROUND) || P3DS_IS(TYPE_ROCK); break;
        default: like = P3DS_IS(TYPE_ICE); dislike = !like && (P3DS_IS(TYPE_FIRE) || P3DS_IS(TYPE_BUG)); break; }
    if (MapHeader_IsCave(map)) { like = P3DS_IS(TYPE_ROCK) || P3DS_IS(TYPE_GROUND) || P3DS_IS(TYPE_POISON) || P3DS_IS(TYPE_DARK); dislike = !like && (P3DS_IS(TYPE_FLYING) || P3DS_IS(TYPE_GRASS)); }
    /* spooky places: Route 209 and the Lost Tower, Eterna Forest, the Old Chateau, foggy Route 210 */
    if (map == MAP_HEADER_ROUTE_209 || map == MAP_HEADER_ROUTE_209_LOST_TOWER_1F || map == MAP_HEADER_ROUTE_209_LOST_TOWER_2F || map == MAP_HEADER_ROUTE_209_LOST_TOWER_3F
        || map == MAP_HEADER_ETERNA_FOREST || map == MAP_HEADER_OLD_CHATEAU || map == MAP_HEADER_ROUTE_210_SOUTH) {
        if (P3DS_IS(TYPE_GHOST) || P3DS_IS(TYPE_DARK)) { like = 1; dislike = 0; } else if (!like && rnd % 3 == 0) return P3DS_GL_QUESTION; }
#undef P3DS_IS
    if (like) { *hop = 1; return (friend >= 120 || (rnd & 1)) ? P3DS_GL_HEART : P3DS_GL_NOTES; }
    if (dislike) return P3DS_GL_DOTS;
    if (friend >= 200 && rnd % 4 == 0) { *hop = 1; return P3DS_GL_HEART; } /* just happy to be with you */
    return P3DS_GL_NONE;
}
static void p3dsPartnerTick(FieldSystem *fieldSystem, P3DSFol *f, int task)
{
    static int moodT = 600; static unsigned r = 0x6C8E9CF5u;
    if (p3dsFolGlyphT > 0) p3dsFolGlyphT--;
    if (p3dsFolHop > 0) p3dsFolHop--;
    if (p3dsFolLookT > 0 && --p3dsFolLookT == 0) p3dsFolLookX = -1;
    if (!p3dsTownLife(2) || task || f->talkPend) return;
    if (moodT > 0) { moodT--; return; }
    r ^= r << 13; r ^= r >> 17; r ^= r << 5; r += f->anim;
    int hop = 0; const int g = p3dsPartnerMood(fieldSystem, f, !f->moving && f->idleT >= 240, r % 1000, &hop);
    moodT = g ? 1500 + (int)((r >> 10) % 1500) : 600 + (int)((r >> 12) % 600);
    if (!g) return;
    P3DS_FolReact(g, g == P3DS_GL_ZZ ? 180 : 110, hop, -1, 0);
    PSPNativeMemLog("[PARTNER] mood: species %d shows emote %d%s", f->species, g, hop ? " and hops" : "");
}
/* 0311: festivals. Real-calendar holidays first (New Year Dec 31 - Jan 2, Valentine Feb 12-14, Halloween Oct 24-31, Christmas
   Dec 18-26), otherwise the weekend (Saturday, Sunday) of each weekly season of the living world is that season's festival. */
enum { P3DS_EV_NONE, P3DS_EV_NEWYEAR, P3DS_EV_VALENTINE, P3DS_EV_HALLOWEEN, P3DS_EV_CHRISTMAS, P3DS_EV_SPRING, P3DS_EV_SUMMER, P3DS_EV_AUTUMN, P3DS_EV_WINTER };
static int p3dsEventToday(void)
{
    RTCDate d; RTCTime t; GetCurrentDateTime(&d, &t);
    const int m = (int)d.month, dd = (int)d.day;
    if ((m == 12 && dd == 31) || (m == 1 && dd <= 2)) return P3DS_EV_NEWYEAR;
    if (m == 2 && dd >= 12 && dd <= 14) return P3DS_EV_VALENTINE;
    if (m == 10 && dd >= 24) return P3DS_EV_HALLOWEEN;
    if (m == 12 && dd >= 18 && dd <= 26) return P3DS_EV_CHRISTMAS;
    const int day = p3dsSeasonDay(NULL), wd = (day + 6) % 7; /* 0 Sunday .. 6 Saturday */
    if (day >= 0 && (wd == 0 || wd == 6)) return P3DS_EV_SPRING + p3dsSeason(day);
    return P3DS_EV_NONE;
}
/* the festival's limited-time guests (on land): one of four by r; 0 = no festival today */
static int p3dsFestivalGuest(unsigned r)
{
    static const u16 kGuest[9][4] = { { 0, 0, 0, 0 },
        { 172, 173, 174, 175 }, /* New Year: Pichu Cleffa Igglybuff Togepi */
        { 209, 113, 35, 39 },   /* Valentine: Snubbull Chansey Clefairy Jigglypuff */
        { 92, 200, 355, 353 },  /* Halloween: Gastly Misdreavus Duskull Shuppet */
        { 225, 361, 220, 124 }, /* Christmas: Delibird Snorunt Swinub Jynx */
        { 187, 191, 12, 43 },   /* spring flowers: Hoppip Sunkern Butterfree Oddish */
        { 313, 314, 25, 309 },  /* summer fireworks: Volbeat Illumise Pikachu Electrike */
        { 35, 173, 39, 203 },   /* autumn moon viewing: Clefairy Cleffa Jigglypuff Girafarig */
        { 225, 220, 361, 215 }, /* winter snow: Delibird Swinub Snorunt Sneasel */
    };
    const int ev = p3dsEventToday();
    return ev > 0 && ev < 9 ? kGuest[ev][r & 3] : 0;
}
static int p3dsTownMap(int map)
{
    return map == MAP_HEADER_TWINLEAF_TOWN || map == MAP_HEADER_SANDGEM_TOWN || map == MAP_HEADER_JUBILIFE_CITY || map == MAP_HEADER_OREBURGH_CITY
        || map == MAP_HEADER_FLOAROMA_TOWN || map == MAP_HEADER_ETERNA_CITY || map == MAP_HEADER_HEARTHOME_CITY || map == MAP_HEADER_SOLACEON_TOWN
        || map == MAP_HEADER_VEILSTONE_CITY || map == MAP_HEADER_CELESTIC_TOWN || map == MAP_HEADER_PASTORIA_CITY || map == MAP_HEADER_CANALAVE_CITY
        || map == MAP_HEADER_SNOWPOINT_CITY || map == MAP_HEADER_SUNYSHORE_CITY || map == MAP_HEADER_FIGHT_AREA || map == MAP_HEADER_SURVIVAL_AREA
        || map == MAP_HEADER_RESORT_AREA || map == MAP_HEADER_POKEMON_LEAGUE;
}
/* 0309: closed shops. A Poke Mart's door (global tile) does not open between 22:00 and 04:00: field_control.c drops the walk keys
   toward it (FieldInput_Update, so no step and no warp) and a toast says why. Centers, gyms and houses stay open. */
int P3DS_TownShopClosed(FieldSystem *fieldSystem, int dir)
{
    static const struct { u16 map, x, z; } kShop[] = {
        { MAP_HEADER_CANALAVE_CITY, 53, 740 }, { MAP_HEADER_ETERNA_CITY, 309, 548 }, { MAP_HEADER_FIGHT_AREA, 660, 429 }, { MAP_HEADER_FLOAROMA_TOWN, 184, 657 },
        { MAP_HEADER_HEARTHOME_CITY, 477, 710 }, { MAP_HEADER_JUBILIFE_CITY, 179, 766 }, { MAP_HEADER_OREBURGH_CITY, 285, 746 }, { MAP_HEADER_PASTORIA_CITY, 601, 844 },
        { MAP_HEADER_SANDGEM_TOWN, 187, 842 }, { MAP_HEADER_SNOWPOINT_CITY, 353, 232 }, { MAP_HEADER_SOLACEON_TOWN, 571, 665 }, { MAP_HEADER_SUNYSHORE_CITY, 853, 768 },
        { MAP_HEADER_SURVIVAL_AREA, 663, 338 }, { MAP_HEADER_VEILSTONE_CITY, 701, 603 } };
    static int toastT;
    if (toastT > 0) toastT--;
    if (dir < 0 || dir > 3 || !fieldSystem || !fieldSystem->location || !fieldSystem->playerAvatar || !p3dsTownLife(1)) return 0;
    MapObject *pl = PlayerAvatar_GetMapObject(fieldSystem->playerAvatar); if (!pl) return 0;
    const int map = fieldSystem->location->mapHeaderID, x = MapObject_GetX(pl) + (dir == 2 ? -1 : dir == 3 ? 1 : 0), z = MapObject_GetZ(pl) + (dir == 0 ? -1 : dir == 1 ? 1 : 0);
    for (unsigned i = 0; i < sizeof kShop / sizeof kShop[0]; i++) {
        if (map != kShop[i].map || x != kShop[i].x || z != kShop[i].z) continue;
        RTCDate d; RTCTime t; GetCurrentDateTime(&d, &t);
        if (t.hour >= 4 && t.hour < 22) return 0;
        if (toastT <= 0) { extern void P3DS_Toast(const char *); P3DS_Toast("MART CLOSED TILL 4 AM"); Sound_PlayEffect(SEQ_SE_DP_WALL_HIT_sseq);
            PSPNativeMemLog("[SHOP] closed at %u:00: map %d door %d,%d", (unsigned)t.hour, map, x, z); toastT = 150; }
        return 1;
    }
    return 0;
}
static void p3dsSeasonFrame(FieldSystem *fieldSystem);
static void P3DS_FollowerFrame(FieldSystem *fieldSystem)
{
    P3DS_TrkFieldFrame(fieldSystem); /* SoulSilver 0120 */
    P3DS_AchFieldFrame(fieldSystem); /* SoulSilver 0145/0213 */
    P3DS_TaskFieldFrame(fieldSystem); /* SoulSilver 0312 daily_tasks */
    P3DS_AmbientWeatherFrame(fieldSystem); /* SoulSilver ambient weather */
    p3dsSeasonFrame(fieldSystem); /* SoulSilver 0319 weather_fx */
    if (fieldSystem) p3dsMapSnap(fieldSystem);
    P3DS_HuntGameFrame(fieldSystem);
    { extern int P3DS_MapOutdoor; if (fieldSystem && fieldSystem->location) P3DS_MapOutdoor = MapHeader_IsOutdoors(fieldSystem->location->mapHeaderID) != 0; } /* run 73 wide_edgefill */
    /* run 67 cheats (all default off, config.txt cheat_*): only values real Platinum accepts are written
       (money 999999 = the game's own cap, Rare Candy 99 of max 999, egg cycles 0 = an egg about to hatch). Checked
       every 30 frames, only when no field task (menu/script) runs. */
    if (fieldSystem && fieldSystem->saveData && !FieldSystem_IsRunningTask(fieldSystem)) {
        extern int P3DS_Cheat(int); static unsigned ct;
        if (++ct % 30 == 0) {
            if (P3DS_Cheat(0)) { TrainerInfo *ti = SaveData_GetTrainerInfo(fieldSystem->saveData); if (TrainerInfo_Money(ti) < 999999) TrainerInfo_SetMoney(ti, 999999); }
            if (P3DS_Cheat(5)) { Bag *bag = SaveData_GetBag(fieldSystem->saveData); u16 q = Bag_GetItemQuantity(bag, 50 /* Rare Candy */, HEAP_ID_FIELD1);
                if (q < 99) Bag_TryAddItem(bag, 50, 99 - q, HEAP_ID_FIELD1); }
            if (P3DS_Cheat(3)) { Party *party = SaveData_GetParty(fieldSystem->saveData); int egg = 0;
                for (int i = 0; party && i < Party_GetCurrentCount(party); i++) { Pokemon *m = Party_GetPokemonBySlotIndex(party, i);
                    if (Pokemon_GetValue(m, MON_DATA_IS_EGG, NULL) && !Pokemon_GetValue(m, MON_DATA_CHECKSUM_FAILED, NULL)) { egg = 1;
                        if (Pokemon_GetValue(m, MON_DATA_FRIENDSHIP, NULL) != 0) { u8 z = 0; Pokemon_SetValue(m, MON_DATA_FRIENDSHIP, &z); } } }
                if (egg) { Daycare *dc = SaveData_GetDaycare(fieldSystem->saveData); if (Daycare_GetStepCounter(dc) < 250) Daycare_SetStepCounter(dc, 250); } }
        }
    }
    /* run 64 repel_prompt=1 (default): when a Repel wears off and the bag still has one, after the game's own
       "wore off" message a port Yes/No asks "Use another?". Yes uses it exactly like the Bag does: Bag_TryRemoveItem
       + repel steps = the item's own effect param (Item_LoadParam) + the Bag's SE. Game input is held while asking. */
    if (fieldSystem && fieldSystem->saveData) {
        extern volatile int P3DS_RepelAsk, P3DS_RepelLast, P3DS_PromptOpen, P3DS_PromptResult; extern char P3DS_PromptText[64];
        static int wait, item; extern int P3DS_RepelPromptCfg(void); int cfg = P3DS_RepelPromptCfg();
        static int rpt = -1; if (rpt < 0) rpt = P3DS_CfgInt("repel_prompt_test", 0); /* run 66: cached (was an SD fopen every frame = the run 64/65 FPS drop) */
        if (rpt > 0) { static int once; if (!once) { once = 1; u8 *rs = SpecialEncounter_GetRepelSteps(SaveData_GetSpecialEncounters(fieldSystem->saveData)); if (*rs == 0) *rs = 2; PSPNativeMemLog("[REPEL] test: repel steps set to %d", *rs); } }
        if (P3DS_RepelAsk == 1) { if (!cfg) P3DS_RepelAsk = 0; else if (FieldSystem_IsRunningTask(fieldSystem)) wait = 0; else if (++wait >= 8) {
            P3DS_RepelAsk = 0; wait = 0; item = 0;
            Bag *bag = SaveData_GetBag(fieldSystem->saveData);
            if ((P3DS_RepelLast == 76 || P3DS_RepelLast == 77 || P3DS_RepelLast == 79) && Bag_CanRemoveItem(bag, P3DS_RepelLast, 1, HEAP_ID_FIELD1)) item = P3DS_RepelLast;
            else { static const u16 kR[3] = { 79, 76, 77 }; for (int i = 0; i < 3 && !item; i++) if (Bag_CanRemoveItem(bag, kR[i], 1, HEAP_ID_FIELD1)) item = kR[i]; }
            PSPNativeMemLog("[REPEL] wore off; bag item %d", item);
            if (item) { snprintf(P3DS_PromptText, 64, "Use another %s?", item == 77 ? "Max Repel" : item == 76 ? "Super Repel" : "Repel"); P3DS_PromptResult = -1; P3DS_PromptOpen = 1; } } }
        if (P3DS_PromptOpen == 2) {
            P3DS_PromptOpen = 0;
            SpecialEncounter *se = SaveData_GetSpecialEncounters(fieldSystem->saveData);
            if (P3DS_PromptResult == 1 && item && SpecialEncounter_RepelStepsEmpty(se) && Bag_TryRemoveItem(SaveData_GetBag(fieldSystem->saveData), item, 1, HEAP_ID_FIELD1)) {
                *SpecialEncounter_GetRepelSteps(se) = (u8)Item_LoadParam(item, ITEM_PARAM_EFFECT_PARAM, HEAP_ID_FIELD1);
                Sound_PlayEffect(SEQ_SE_DP_CARD2_sseq); P3DS_RepelLast = item;
                PSPNativeMemLog("[REPEL] used item %d -> %d steps", item, *SpecialEncounter_GetRepelSteps(se));
                { extern void P3DS_Toast(const char *); P3DS_Toast(item == 77 ? "Used a Max Repel" : item == 76 ? "Used a Super Repel" : "Used a Repel"); }
            } else PSPNativeMemLog("[REPEL] declined (%d)", P3DS_PromptResult);
        }
    }
    P3DSFol *f = (P3DSFol *)P3DS_FolMem;
    /* run 64 (Big build 5b) touch Start menu: the settings app's "Menu" tab sets P3DS_StartReq = START_MENU_OPTION_*.
       When the field is idle the game's own Start menu is opened (X pressed for 2 polls) with the cursor preset to that
       option (fieldSystem->menuCursorPos, the game's own "last used" memory); A is only sent if start_menu.c reports
       the option exists in this menu (P3DS_StartReqFound), else the menu simply stays open. Real menus, real flow. */
    {
        extern volatile int P3DS_StartReq, P3DS_StartReqFound; extern volatile unsigned P3DS_InjectKeys; extern volatile int P3DS_InjectFrames;
        static int st, wait;
        if (st == 0 && P3DS_StartReq >= 0) {
            if (!FieldSystem_IsRunningTask(fieldSystem) && P3DS_InjectFrames <= 0) {
                fieldSystem->menuCursorPos = P3DS_StartReq; P3DS_StartReqFound = 0; P3DS_InjectKeys = 1u << 10; P3DS_InjectFrames = 2; st = 1; wait = 0;
                PSPNativeMemLog("[STARTAPP] open start menu for option %d", P3DS_StartReq);
            } else if (++wait > 180) { PSPNativeMemLog("[STARTAPP] field busy, request %d dropped", P3DS_StartReq); P3DS_StartReq = -1; wait = 0; }
        } else if (st == 1) {
            if (FieldSystem_IsRunningTask(fieldSystem) && P3DS_StartReqFound) {
                if (++wait >= 10) { P3DS_InjectKeys = 1u; P3DS_InjectFrames = 2; PSPNativeMemLog("[STARTAPP] select option %d", P3DS_StartReq); st = 0; P3DS_StartReq = -1; wait = 0; }
            } else if (++wait > 90) { PSPNativeMemLog("[STARTAPP] option %d not in the menu (found %d), left open", P3DS_StartReq, P3DS_StartReqFound); st = 0; P3DS_StartReq = -1; wait = 0; }
        }
    }
    /* run 63 player_trace=1 (debug, default 0): log the player object's status/facing/moving/state on every change */
    {
        static int pt = -1; static u32 last = 0xFFFFFFFF;
        if (pt < 0) pt = P3DS_CfgInt("player_trace", 0);
        if (pt > 0 && fieldSystem && fieldSystem->playerAvatar) {
            MapObject *pl = PlayerAvatar_GetMapObject(fieldSystem->playerAvatar);
            if (pl) {
                u32 st = MapObject_GetStatus(pl);
                u32 key = (st & 0x1FFC0) ^ (u32)MapObject_GetFacingDir(pl) << 20 ^ (u32)MapObject_GetMovingDir(pl) << 24 ^ (u32)PlayerAvatar_GetPlayerState(fieldSystem->playerAvatar) << 28;
                { static unsigned fc; if (++fc % 10 == 0) { u8 *dd = (u8 *)sub_02062AF0(pl); Billboard *bb = dd ? *(Billboard **)(dd + 4) : NULL;
                    if (bb && fc % 60 == 0) { const u8 *ti = bb->gfxSequence.textureIdx; const u16 *sf = bb->gfxSequence.startFrame; PSPNativeMemLog("[PLTR3] seq sf %p ti %p pi %p | sf %u %u %u %u %u %u %u %u | ti %u %u %u %u %u %u %u %u %u %u %u %u", (void *)sf, (void *)ti, (void *)bb->gfxSequence.plttIdx, sf[0], sf[1], sf[2], sf[3], sf[4], sf[5], sf[6], sf[7], ti[0], ti[1], ti[2], ti[3], ti[4], ti[5], ti[6], ti[7], ti[8], ti[9], ti[10], ti[11]); }
                    PSPNativeMemLog("[PLTR2] gfx %d anim %lu last %d/%d bb %p anim# %d frame %ld mgr4 %lu mpause %d f7c %d st %08lx bbst %d draw %d mdl %p tex %p atex %p key %08lx | absf %d tidx %d pidx %d seq %lu mat0 %08lx texd %08lx", MapObject_GetGraphicsID(pl), (unsigned long)sub_02062A14(pl), dd ? (s8)dd[2] : -9, dd ? (s8)dd[3] : -9, (void *)bb,
                        bb ? Billboard_GetAnimNum(bb) : -1, bb ? (long)Billboard_GetAnimFrameNum(bb) : -1L, (unsigned long)MapObjectMan_CheckStatus(MapObject_MapObjectManager(pl), 1 << 2), MapObject_IsMovementPaused(pl), sub_02062F7C(pl), (unsigned long)st, bb ? bb->state : -1, bb ? bb->draw : -1, bb ? (void *)bb->model : NULL, bb ? (void *)bb->texture : NULL, bb ? (void *)bb->animTexture : NULL, bb ? (unsigned long)bb->texKey : 0UL, bb ? (int)(bb->frameNum >> 12) : -1, bb ? BillboardGfxSequence_GetTexPlttIndexAt(&bb->gfxSequence, bb->frameNum >> 12).textureIdx : -1, bb ? BillboardGfxSequence_GetTexPlttIndexAt(&bb->gfxSequence, bb->frameNum >> 12).plttIdx : -1, bb ? (unsigned long)bb->gfxSequence.seqCount : 0UL, bb && bb->model ? (unsigned long)NNS_G3dGetMatDataByIdx(NNS_G3dGetMat(bb->model), 0)->texImageParam : 0UL, bb && bb->animTexture ? (unsigned long)NNS_G3dGetTexDataByIdx(bb->animTexture, BillboardGfxSequence_GetTexPlttIndexAt(&bb->gfxSequence, bb->frameNum >> 12).textureIdx)->texImageParam : 0UL); } }
                if (key != last) { last = key; PSPNativeMemLog("[PLTR] status %08lx (40 pausemove 80 lockdir 100 pauseanim) face %d move %d state %d tile %d,%d task %d", (unsigned long)st, MapObject_GetFacingDir(pl), MapObject_GetMovingDir(pl), PlayerAvatar_GetPlayerState(fieldSystem->playerAvatar), MapObject_GetX(pl), MapObject_GetZ(pl), FieldSystem_IsRunningTask(fieldSystem)); }
            }
        }
    }
    if (!P3DS_FollowerCfg() || !P3DS_FollowerOpen()) { f->valid = 0; return; }
    if (!fieldSystem || !fieldSystem->playerAvatar || !fieldSystem->mapObjMan || !fieldSystem->location || !fieldSystem->saveData) return;
    MapObject *pl = PlayerAvatar_GetMapObject(fieldSystem->playerAvatar);
    if (!pl) return;
    int map = fieldSystem->location->mapHeaderID;
    int x = MapObject_GetX(pl), z = MapObject_GetZ(pl);
    VecFx32 pos;
    MapObject_GetPosPtr(pl, &pos);
    int state = PlayerAvatar_GetPlayerState(fieldSystem->playerAvatar);
    int task = FieldSystem_IsRunningTask(fieldSystem);
    int hide = state != PLAYER_AVATAR_WALKING || FieldMap_InDistortionWorld(fieldSystem) == TRUE
        || MapObjMan_GetLocalMapObjByMovementType(fieldSystem->mapObjMan, MOVEMENT_TYPE_FOLLOW_PLAYER) != NULL
        || SystemFlag_CheckHasPartner(SaveData_GetVarsFlags(fieldSystem->saveData))
        || SystemFlag_CheckSafariGameActive(SaveData_GetVarsFlags(fieldSystem->saveData)) /* 2026-12-15 sweep */
        || MapObject_IsHidden(pl);
    /* a map header change alone is not a warp (Route 212 north/south etc. are seamless); warps are caught by the
       tile jump / field task tests below */
    f->map = map;
    {
        static int lastWhy = -1;
        int why = (state != PLAYER_AVATAR_WALKING) | (FieldMap_InDistortionWorld(fieldSystem) == TRUE) << 1
            | (MapObjMan_GetLocalMapObjByMovementType(fieldSystem->mapObjMan, MOVEMENT_TYPE_FOLLOW_PLAYER) != NULL) << 2
            | (SystemFlag_CheckHasPartner(SaveData_GetVarsFlags(fieldSystem->saveData)) != 0) << 3 | (MapObject_IsHidden(pl) != 0) << 4
            | (task != 0) << 5 | f->valid << 6;
        if (why != lastWhy) { PSPNativeMemLog("[FOL] state %d hide-bits %x (1 notwalk 2 dw 4 partnerobj 8 partnerflag 10 hidden 20 task 40 valid) map %d tile %d,%d", state, why, map, x, z); lastWhy = why; }
    }
    if (hide) { if (f->hiddenFrames < 100000) f->hiddenFrames++; f->valid = 0; f->map = map; f->px = x; f->pz = z; f->ppos = pos; f->lpos = pos; f->lx = x; f->lz = z; return; }
    if (x != f->px || z != f->pz) {
        int dx = x - f->px, dz = z - f->pz, ad = (dx < 0 ? -dx : dx) + (dz < 0 ? -dz : dz);
        /* a step already under way when a script/task starts (a trainer's sight, a sign) is still followed; a
           second one inside the same task is scripted movement (cutscene, rock climb, door exit): hide */
        if (task) f->taskSteps++;
        if (f->taskSteps > 1 || ad > 2 || (dx && dz)) {
            /* scripted / warped / rock climb etc: hide until the next normal step */
            f->valid = 0;
        } else {
            VecFx32 L = f->ppos; /* the player stood on the tile it just left */
            if (!f->valid) { f->cur = L; f->valid = 1;
                /* run 64 follower_ballpop=1 (default): after a warp / door / scripted scene (hidden >= 20 frames) the
                   follower comes out of its ball: ball sound (the game's own SE) + it grows in over 12 frames. Render only. */
                { static int bp = -1; if (bp < 0) { bp = P3DS_CfgInt("follower_ballpop", 1) != 0; PSPNativeMemLog("[FOL] follower_ballpop=%d", bp); }
                  if (bp && f->hiddenFrames >= 20) { f->popT = 12; Sound_PlayEffect(SEQ_SE_DP_BOWA_sseq); PSPNativeMemLog("[FOL] ball pop after %d hidden frames", f->hiddenFrames); } } }
            f->from = f->cur;
            f->to = L;
            f->steps = ad;
            fx32 mdx = f->to.x - f->from.x, mdz = f->to.z - f->from.z;
            if (p3dsFolAbs(mdx) > 3 * 16 * FX32_ONE || p3dsFolAbs(mdz) > 3 * 16 * FX32_ONE) f->from = f->to; /* out of reach: snap */
            mdx = f->to.x - f->from.x; mdz = f->to.z - f->from.z;
            if (mdx || mdz) f->dir = p3dsFolAbs(mdx) >= p3dsFolAbs(mdz) ? (mdx < 0 ? 2 : 3) : (mdz < 0 ? 0 : 1);
            else f->dir = dz < 0 ? 0 : dz > 0 ? 1 : dx < 0 ? 2 : 3;
            f->lpos = L;
            PSPNativeMemLog("[FOL] step %d,%d->%d,%d dir %d mdx %d mdz %d", f->px, f->pz, x, z, f->dir, mdx >> 12, mdz >> 12);
            f->tileSteps++;
        }
        f->px = x; f->pz = z;
    }
    if (!task) f->taskSteps = 0;
    f->ppos = pos;
    if (!f->valid) { if (f->hiddenFrames < 100000) f->hiddenFrames++; return; }
    f->hiddenFrames = 0;
    if (!P3DS_FollowerMon(fieldSystem, f)) return;
    /* progress of the player's current step from lpos towards its new tile */
    fx32 done = p3dsFolAbs(pos.x - f->lpos.x) + p3dsFolAbs(pos.z - f->lpos.z), len = f->steps * 16 * FX32_ONE;
    fx32 t = len > 0 ? (fx32)(((s64)done << 12) / len) : FX32_ONE;
    if (t > FX32_ONE) t = FX32_ONE;
    if (t < 0) t = 0;
    f->moving = t < FX32_ONE && (f->from.x != f->to.x || f->from.z != f->to.z);
    f->cur.x = f->from.x + FX_Mul(f->to.x - f->from.x, t);
    f->cur.y = f->from.y + FX_Mul(f->to.y - f->from.y, t);
    f->cur.z = f->from.z + FX_Mul(f->to.z - f->from.z, t);
    if (!f->moving) f->from = f->cur;
    /* don't stand on the player (first frame after a reversal etc.) */
    if (p3dsFolAbs(f->cur.x - pos.x) < 4 * FX32_ONE && p3dsFolAbs(f->cur.z - pos.z) < 4 * FX32_ONE && !f->moving && !p3dsFolDbg()) return;
    f->anim++;
    P3DS_FollowerTalk(fieldSystem, f, pos, task);
    p3dsPartnerTick(fieldSystem, f, task); /* SoulSilver 0310 partner moods / 0301 reactions */

    /* draw: view-space quad at the follower's feet, bottom-centred, w x w world units (1 texel = 1 unit) */
    NNS_G3dGeFlushBuffer();
    /* anchored at the sprite centre (w/2 above the feet) like the overworld billboards, so the depth order against
       the player/NPC sprites matches the game's: south of the player = in front, north = behind */
    VecFx32 v, c = f->cur;
    if (p3dsFolGap() && !p3dsFolDbg()) {
        fx32 ddx = f->cur.x - pos.x, ddz = f->cur.z - pos.z;
        /* behind the player on screen (north) the sprite rises over the player's head: more room there */
        int north = ddz < -2 * FX32_ONE && p3dsFolAbs(ddx) <= p3dsFolAbs(ddz);
        fx32 g = ((f->w == 64 ? (north ? 12 : 8) : (north ? 8 : 4)) + (p3dsFolBig(f->species) ? 8 : 0)) * FX32_ONE;
        if (g) { if (ddx > 2 * FX32_ONE) c.x += g; else if (ddx < -2 * FX32_ONE) c.x -= g; if (ddz > 2 * FX32_ONE) c.z += g; else if (ddz < -2 * FX32_ONE) c.z -= g; }
    }
    c.y += (f->w / 2) * FX32_ONE;
    if (p3dsFolHop > 0) { const int h = 16 - p3dsFolHop; c.y += (h * (16 - h) / 8) * FX32_ONE; } /* 0301/0310: a happy hop */
    if (p3dsFolDbg()) c = pos, c.y += (f->w / 2) * FX32_ONE, c.x += 32 * FX32_ONE; /* calibration: beside the player */
    MTX_MultVec43(&c, NNS_G3dGlbGetCameraMtx(), &v);
    { extern void P3DS_FolEmoteAt(int, int); const MtxFx44 *P = NNS_G3dGlbGetProjectionMtx(); /* run 71: bubble anchor (head top) in DS screen px */
      fx32 vx = v.x, vy = v.y + (f->w / 2 + 2) * FX32_ONE, vz = v.z;
      s64 cx = (s64)vx * P->_00 + (s64)vy * P->_10 + (s64)vz * P->_20 + ((s64)P->_30 << 12);
      s64 cy = (s64)vx * P->_01 + (s64)vy * P->_11 + (s64)vz * P->_21 + ((s64)P->_31 << 12);
      s64 cw = (s64)vx * P->_03 + (s64)vy * P->_13 + (s64)vz * P->_23 + ((s64)P->_33 << 12);
      if (cw > 0) P3DS_FolEmoteAt((int)(128 + 128 * cx / cw), (int)(96 - 96 * cy / cw)); }
    v.y += 3 * FX32_ONE; /* HGSS frames sit ~3 px lower in their 32x32 cell than Platinum's (emu-measured) */
    /* run 59: never in front of the player. A follower on the tile south of the player (walking up) is nearer the
       camera, and its 32-px sprite then covered the player's legs ("sitting on" the player). Within 1.5 tiles of the
       player its quad is pushed to just behind the player's sprite depth (view z, camera looks down -z), so the player
       always overlaps it, like HGSS. Off = follower_behind=0. */
    if (p3dsFolBehind() && !p3dsFolDbg() && p3dsFolAbs(f->cur.x - pos.x) < 24 * FX32_ONE && p3dsFolAbs(f->cur.z - pos.z) < 24 * FX32_ONE) {
        VecFx32 pc = pos, pv;
        pc.y += 16 * FX32_ONE;
        MTX_MultVec43(&pc, NNS_G3dGlbGetCameraMtx(), &pv);
        if (v.z > pv.z - 2 * FX32_ONE) v.z = pv.z - 2 * FX32_ONE;
    }
    /* run 71 follower_idle=1 (default): after ~3 s standing still the follower looks around (left / right / at you,
       its own 4 direction frames) every couple of seconds, and its step cycle slows down; any move resets it. */
    int dir = f->dir;
    { static int ic = -1; if (ic < 0) { ic = P3DS_CfgInt("follower_idle", 1) != 0; PSPNativeMemLog("[FOL] follower_idle=%d", ic); }
      if (f->moving || task || f->talkPend) f->idleT = 0; else if (f->idleT < 100000) f->idleT++;
      if (ic && f->idleT > 180) { int ph = (f->idleT - 180) / 75, sel = (int)(((unsigned)ph * 2654435761u + (unsigned)f->species) >> 28) & 7;
          static const signed char kLook[8] = { -1, 2, 3, -1, 1, 2, -1, 3 }; if (kLook[sel] >= 0) dir = kLook[sel]; } }
    if (p3dsFolLookX >= 0 && !f->moving) { /* 0301: it looks at what it reacted to (a shiny, one of its kind) */
        const int fx = (int)(f->cur.x / (16 * FX32_ONE)), fz = (int)(f->cur.z / (16 * FX32_ONE)), ddx = p3dsFolLookX - fx, ddz = p3dsFolLookZ - fz;
        if (ddx || ddz) dir = (ddx < 0 ? -ddx : ddx) >= (ddz < 0 ? -ddz : ddz) ? (ddx < 0 ? 2 : 3) : (ddz < 0 ? 0 : 1); }
    int w = f->w, fr = dir * 2 + ((f->anim >> (f->moving ? 3 : (f->idleT > 180 ? 5 : 4))) & 1), flip = 0;
    if (!p3dsFolSideFix()) { /* run 58 mapping (side views backwards) */
        if (dir == 2) flip = 1;
        if (dir == 3) fr = 4 + ((f->anim >> (f->moving ? 3 : 4)) & 1); }
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_PushMtx();
    G3_Identity();
    G3_Translate(v.x, v.y, v.z);
    G3_Scale(16 * FX32_ONE, 16 * FX32_ONE, 16 * FX32_ONE);
    G3_PolygonAttr(GX_LIGHTMASK_NONE, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31, GX_POLYGON_ATTR_MISC_FOG);
    G3_TexImageParam(GX_TEXFMT_PLTT16, GX_TEXGEN_NONE, w == 64 ? GX_TEXSIZE_S64 : GX_TEXSIZE_S32, w == 64 ? GX_TEXSIZE_T64 : GX_TEXSIZE_T32,
        GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_TRNS, 0x7FFF8);
    G3_TexPlttBase(0x1FF00 + fr * 16, GX_TEXFMT_PLTT16);
    G3_Color(GX_RGB(31, 31, 31));
    fx16 hw = (fx16)((w / 2) * FX16_ONE / 16);
    if (f->popT > 0) { hw = (fx16)(hw * (12 - f->popT + 1) / 13); f->popT--; }
    fx32 s0 = flip ? w * FX32_ONE : 0, s1 = flip ? 0 : w * FX32_ONE;
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(s0, 0); G3_Vtx(-hw, hw, 0);
    G3_TexCoord(s0, w * FX32_ONE); G3_Vtx(-hw, -hw, 0);
    G3_TexCoord(s1, w * FX32_ONE); G3_Vtx(hw, -hw, 0);
    G3_TexCoord(s1, 0); G3_Vtx(hw, hw, 0);
    G3_End();
    if (p3dsFolGlyphT > 0) p3dsGlyph(p3dsFolGlyph, hw, f->anim); /* 0301/0310 emote over its head */
    G3_PopMtx(1);
}

/* run 73 wild_vis (default 0): visible wild Pokemon. Port-drawn quads like the follower (followers.bin sprites, texture
   slots 1..4 = magic address 0x7FFF8 - slot*8), never map objects, never saved, invisible to scripts. Spawn only on
   grass encounter tiles 4..8 tiles from the player (species/level from the map's grass table, game slot rates), wander
   one grass tile every 40..90 frames, despawn > 12 tiles away / map change / warp / task / not walking. The player
   stepping onto one (or it onto the player) starts the normal wild battle for that species and level, then it is
   removed. wild_vis_test=1: one wild_vis_species standing 2 tiles in front of the player (drawing test, no battle). */
/* SoulSilver phase 2 (0281-0283, ported 2026-11-25): wilds never walk onto an NPC or another wild (a moving one keeps
   its old tile until the step ends); an NPC walking onto one makes it step aside, or slip away if boxed in; spawn
   randomness is mixed with the console clock at boot and on every map entry. wild_vis_alive=1 (default 1, psp_ctru.c kCfgDefaults): each spawn
   gets a pace (calm, lazy, lively), unbothered ones often just turn and look around, curious ones (one in three) come over
   when the player stands still for 3 s and stop next to them, lively ones step away from a player 2 tiles off, and when
   the time of day changes the old ones go home one by one. wild_vis_cries=1 (default 1): one within 7 tiles calls now
   and then (panned and quieter with distance, never over another cry). */
/* SoulSilver 0301-0305 (ported 2026-12-14, all inside wild_vis_alive=1): the visible wilds notice you ("!", or "?" for the
   dazed ones), size up your lead (the same species comes over, a much stronger lead scares them off, a clearly stronger wild
   charges), drink at the water's edge, and some do what their species is known for (see p3dsAliveMove). Lost young call for
   their parent, curious ones tag along for a few steps, a little parade sometimes passes, ghosts float half see-through, a
   swarm fills most spawns, and the weather favours fitting types. Around you: bugs and birds fly over, a ghost drifts by on
   haunted nights, fish make rings on the water, eyes blink in the tall grass at night, a shooting star crosses a clear night
   sky (one in six grants a wish: the next spawn is a Clefairy), and a rainbow can follow the rain. Your partner (follower)
   reacts with a "!" and a hop. Picture and port memory only; battles are the normal wild_vis battles, nothing is saved. */
#include "terrain_collision_manager.h"
#include "map_tile_behavior.h"
typedef struct {
    int on, sp, lv, x, z, fx, fz, t, timer, dir, w, shiny, quirk, curious, cryT;
    int noticed, glyph, glyphT, mood, hop, sleep, young, ghost, vanish, vanishKind, steps, tagN, drinkT, parade, kin, show, special, dex;
} P3DSWild;
static P3DSWild p3dsWild[4];
extern int P3DS_WildLoad(int, int, int); extern void P3DS_WildFree(int);
extern int P3DS_WildGrassTile(FieldSystem *, int, int); extern int P3DS_WildPick(FieldSystem *, unsigned, int *, int *); extern int P3DS_WildBattle(FieldSystem *, int, int);
extern int P3DS_WildLeadInfo(FieldSystem *, int *); extern int P3DS_WildWaterTile(FieldSystem *, int, int); extern int P3DS_WildTallTile(FieldSystem *, int, int);
extern int P3DS_WildSwarmSpecies(FieldSystem *);
extern void P3DS_DexNavGone(int, const char *);
static void p3dsWildKill(int i) { if (p3dsWild[i].on) { if (p3dsWild[i].dex) P3DS_DexNavGone(i + 1, "left the world"); P3DS_WildFree(i + 1); PSPNativeMemLog("[WILD] slot %d despawn species %d", i + 1, p3dsWild[i].sp); } p3dsWild[i].on = 0; }
static void p3dsGlyphTex(void) { G3_TexImageParam(GX_TEXFMT_NONE, GX_TEXGEN_NONE, GX_TEXSIZE_S8, GX_TEXSIZE_T8, GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_USE, 0); }
static void p3dsQuad(int x0, int y0, int x1, int y1, fx16 z) { G3_Vtx((fx16)x0, (fx16)y1, z); G3_Vtx((fx16)x0, (fx16)y0, z); G3_Vtx((fx16)x1, (fx16)y0, z); G3_Vtx((fx16)x1, (fx16)y1, z); }
/* the SoulSilver glyphs, untextured, in the current sprite-centred matrix (hw = half the sprite; 1/16 unit = 1 px) */
static void p3dsGlyph(int kind, fx16 hw, unsigned anim)
{
    const int u = FX16_ONE / 16, y0 = hw + u * 2;
    p3dsGlyphTex();
    if (kind == P3DS_GL_BANG || kind == P3DS_GL_QUESTION || kind == P3DS_GL_HEART || kind == P3DS_GL_DOTS) {
        static const unsigned char kHeart[7][3] = { { 0, 3, 4 }, { 1, 2, 5 }, { 2, 1, 6 }, { 3, 0, 7 }, { 4, 0, 7 }, { 5, 1, 3 }, { 5, 4, 6 } };
        for (int pass = 0; pass < 2; pass++) { /* dark edge, then the glyph */
            const int e = pass ? 0 : u / 2; const fx16 z = pass ? FX16_ONE / 8 : FX16_ONE / 16;
            G3_Color(!pass ? GX_RGB(4, 4, 6) : kind == P3DS_GL_HEART ? GX_RGB(31, 9, 14) : GX_RGB(31, 31, 31));
            G3_Begin(GX_BEGIN_QUADS);
            if (kind == P3DS_GL_BANG) { p3dsQuad(-u - e, y0 + u * 3 - e, u + e, y0 + u * 9 + e, z); p3dsQuad(-u - e, y0 - e, u + e, y0 + u * 2 + e, z); }
            else if (kind == P3DS_GL_QUESTION) {
                p3dsQuad(-u * 3 - e, y0 + u * 8 - e, u * 3 + e, y0 + u * 10 + e, z); p3dsQuad(u - e, y0 + u * 6 - e, u * 3 + e, y0 + u * 9 + e, z);
                p3dsQuad(-u - e, y0 + u * 3 - e, u + e, y0 + u * 7 + e, z); p3dsQuad(-u - e, y0 - e, u + e, y0 + u * 2 + e, z); }
            else if (kind == P3DS_GL_HEART) { for (int k = 0; k < 7; k++) { const int xa = (kHeart[k][1] * 2 - 7) * u / 2, xb = (kHeart[k][2] * 2 - 7) * u / 2, ya = y0 + u * kHeart[k][0];
                    p3dsQuad(xa - e, ya - e, xb + e, ya + u + e, z); } }
            else { const int n = 1 + (int)((anim >> 4) % 3); for (int k = 0; k < n; k++) { const int x0 = (k * 4 - 4) * u - u; p3dsQuad(x0 - e, y0 + u - e, x0 + u * 2 + e, y0 + u * 3 + e, z); } }
            G3_End();
        }
    } else if (kind == P3DS_GL_ZZ) {
        const fx16 z = FX16_ONE / 8; G3_Color(GX_RGB(31, 31, 31));
        for (int k = 0; k < 2; k++) { const int ph = (int)((anim >> 2) + k * 8) % 16, s = u * (k ? 3 : 2), x0 = hw / 2 + u * (2 + k * 3) + u * ph / 8, yb = hw / 2 + u * (ph + k * 4);
            G3_Begin(GX_BEGIN_QUADS);
            p3dsQuad(x0, yb + s * 2 - u / 2, x0 + s * 2, yb + s * 2, z);
            G3_Vtx((fx16)(x0 + s * 2 - u / 2), (fx16)(yb + s * 2), z); G3_Vtx((fx16)x0, (fx16)(yb + u / 2), z); G3_Vtx((fx16)(x0 + u / 2), (fx16)(yb + u / 2), z); G3_Vtx((fx16)(x0 + s * 2), (fx16)(yb + s * 2), z);
            p3dsQuad(x0, yb, x0 + s * 2, yb + u / 2, z);
            G3_End(); }
    } else if (kind == P3DS_GL_NOTES) {
        const fx16 z = FX16_ONE / 8; G3_Color(GX_RGB(31, 20, 26));
        for (int k = 0; k < 2; k++) { const int ph = (int)((anim >> 2) + k * 8) % 16, x0 = (k ? -hw : hw / 2) + u * ((ph & 4) ? 1 : 0), yb = hw / 2 + u * ph;
            G3_Begin(GX_BEGIN_QUADS); p3dsQuad(x0, yb, x0 + u * 2, yb + u * 2, z); p3dsQuad(x0 + u * 3 / 2, yb + u, x0 + u * 2, yb + u * 6, z); G3_End(); }
    } else if (kind == P3DS_GL_SPARK) {
        const fx16 z = FX16_ONE / 8; const int x0 = (anim & 32) ? hw * 3 / 4 : -hw * 3 / 4 - u * 3, yb = hw / 3;
        G3_Color(GX_RGB(31, 30, 4));
        G3_Begin(GX_BEGIN_QUADS);
        G3_Vtx((fx16)x0, (fx16)(yb + u * 4), z); G3_Vtx((fx16)(x0 + u), (fx16)(yb + u * 4), z); G3_Vtx((fx16)(x0 + u * 3), (fx16)(yb + u * 2), z); G3_Vtx((fx16)(x0 + u * 2), (fx16)(yb + u * 2), z);
        G3_Vtx((fx16)(x0 + u), (fx16)(yb + u * 2), z); G3_Vtx((fx16)(x0 + u * 2), (fx16)(yb + u * 2), z); G3_Vtx((fx16)(x0 + u), (fx16)yb, z); G3_Vtx((fx16)x0, (fx16)yb, z);
        G3_End();
    }
    G3_Color(GX_RGB(31, 31, 31));
}
/* a world point to view space, and a view-space matrix at it scaled like the sprites (1 unit = 1/16) */
static VecFx32 p3dsCam(const VecFx32 *c) { VecFx32 v; MTX_MultVec43(c, NNS_G3dGlbGetCameraMtx(), &v); return v; }
static void p3dsFxAt(const VecFx32 *world, int polyId, int alpha, int fog)
{
    const VecFx32 v = p3dsCam(world);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR); G3_PushMtx(); G3_Identity(); G3_Translate(v.x, v.y, v.z); G3_Scale(16 * FX32_ONE, 16 * FX32_ONE, 16 * FX32_ONE);
    G3_PolygonAttr(GX_LIGHTMASK_NONE, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, polyId, alpha, fog ? GX_POLYGON_ATTR_MISC_FOG : 0);
    p3dsGlyphTex();
}
static fx32 p3dsGroundY(FieldSystem *fieldSystem, int tx, int tz, fx32 py) { return TerrainCollisionManager_GetHeight(fieldSystem, py, (tx * 16 + 8) * FX32_ONE, (tz * 16 + 8) * FX32_ONE, NULL); }
/* rings lying on the ground (water ripples): the ring's points go through the camera rotation */
static void p3dsGroundRing(FieldSystem *fieldSystem, int tx, int tz, fx32 py, fx32 r, int alpha, GXRgb col)
{
    static const fx32 kCos[9] = { 4096, 2896, 0, -2896, -4096, -2896, 0, 2896, 4096 }, kSin[9] = { 0, 2896, 4096, 2896, 0, -2896, -4096, -2896, 0 };
    const MtxFx43 *cm = NNS_G3dGlbGetCameraMtx();
    VecFx32 g; g.x = (tx * 16 + 8) * FX32_ONE; g.z = (tz * 16 + 8) * FX32_ONE; g.y = p3dsGroundY(fieldSystem, tx, tz, py) + FX32_ONE / 2;
    fx16 px[9], pyy[9], pz[9];
    for (int k = 0; k < 9; k++) { const fx32 dx = FX_Mul(r, kCos[k]), dz = FX_Mul(r, kSin[k]) * 2 / 3;
        px[k] = (fx16)((FX_Mul(dx, cm->_00) + FX_Mul(dz, cm->_20)) / 16); pyy[k] = (fx16)((FX_Mul(dx, cm->_01) + FX_Mul(dz, cm->_21)) / 16); pz[k] = (fx16)((FX_Mul(dx, cm->_02) + FX_Mul(dz, cm->_22)) / 16); }
    p3dsFxAt(&g, 5, alpha, 1); G3_Color(col);
    G3_Begin(GX_BEGIN_QUADS);
    for (int k = 0; k < 8; k++) { G3_Vtx(px[k] * 3 / 4, pyy[k] * 3 / 4, pz[k] * 3 / 4); G3_Vtx(px[k], pyy[k], pz[k]); G3_Vtx(px[k + 1], pyy[k + 1], pz[k + 1]); G3_Vtx(px[k + 1] * 3 / 4, pyy[k + 1] * 3 / 4, pz[k + 1] * 3 / 4); }
    G3_End(); G3_Color(GX_RGB(31, 31, 31)); G3_PopMtx(1);
}
static int p3dsIsGhost(int sp) { return sp == 92 || sp == 93 || sp == 94 || sp == 200 || (sp >= 353 && sp <= 356) || sp == 425 || sp == 426 || sp == 429 || sp == 442 || sp == 477 || sp == 478; }
static int p3dsFloats(int sp) { return p3dsIsGhost(sp) || (sp >= 187 && sp <= 189); }
static int p3dsDazed(int sp) { return sp == 54 || sp == 79 || sp == 80; }
static int p3dsHasType(int sp, int type) { return (int)SpeciesData_GetSpeciesValue(sp, SPECIES_DATA_TYPE_1) == type || (int)SpeciesData_GetSpeciesValue(sp, SPECIES_DATA_TYPE_2) == type; }
static void p3dsWildDraw(P3DSWild *w, int slot, fx32 py, unsigned anim)
{
    VecFx32 c, v; fx32 tt = w->t >= 16 ? FX32_ONE : w->t * FX32_ONE / 16;
    c.x = ((w->fx * 16 + 8) * FX32_ONE) + FX_Mul((w->x - w->fx) * 16 * FX32_ONE, tt);
    c.z = ((w->fz * 16 + 8) * FX32_ONE) + FX_Mul((w->z - w->fz) * 16 * FX32_ONE, tt);
    c.y = py + (w->w / 2) * FX32_ONE;
    int alpha = 31, frac = 16; /* frac: visible part of the sprite in 1/16 (a digger sinking) */
    if (w->ghost) { int b = (int)((anim >> 3) & 7); if (b > 4) b = 8 - b; c.y += (5 + b) * FX32_ONE; if (w->ghost == 1) alpha = 18; } /* 0304: ghosts and Hoppip float */
    if (w->hop > 0) { const int h = 16 - w->hop; c.y += (h * (16 - h) / 8) * FX32_ONE; } /* hop arc, 8 px high */
    if (w->vanish > 0) { if (w->vanishKind == 1) frac = w->vanish * 16 / 30; else if ((w->vanish >> 1) & 1) return; }
    if (frac < 1) return;
    MTX_MultVec43(&c, NNS_G3dGlbGetCameraMtx(), &v); v.y += 3 * FX32_ONE;
    int moving = w->t < 16, fr = w->dir * 2 + ((anim >> (moving ? 3 : 4)) & 1), sz = w->w;
    if (w->sleep) fr = w->dir * 2; /* asleep: still */
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR); G3_PushMtx(); G3_Identity(); G3_Translate(v.x, v.y, v.z); G3_Scale(16 * FX32_ONE, 16 * FX32_ONE, 16 * FX32_ONE);
    G3_PolygonAttr(GX_LIGHTMASK_NONE, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, alpha < 31 ? 9 + slot : 0, alpha, GX_POLYGON_ATTR_MISC_FOG);
    G3_TexImageParam(GX_TEXFMT_PLTT16, GX_TEXGEN_NONE, sz == 64 ? GX_TEXSIZE_S64 : GX_TEXSIZE_S32, sz == 64 ? GX_TEXSIZE_T64 : GX_TEXSIZE_T32,
        GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_TRNS, 0x7FFF8 - slot * 8);
    G3_TexPlttBase(0x1FF00 + fr * 16, GX_TEXFMT_PLTT16); G3_Color(GX_RGB(31, 31, 31));
    fx16 hw = (fx16)((sz / 2) * FX16_ONE / 16);
    if (w->young) hw = (fx16)(hw * 7 / 10); /* 0303: a young one, drawn smaller */
    { const fx16 top = (fx16)(-hw + 2 * hw * frac / 16); const fx32 tb = sz * FX32_ONE * frac / 16;
      G3_Begin(GX_BEGIN_QUADS);
      G3_TexCoord(0, 0); G3_Vtx(-hw, top, 0); G3_TexCoord(0, tb); G3_Vtx(-hw, -hw, 0);
      G3_TexCoord(sz * FX32_ONE, tb); G3_Vtx(hw, -hw, 0); G3_TexCoord(sz * FX32_ONE, 0); G3_Vtx(hw, top, 0);
      G3_End(); }
    if (w->shiny && ((anim >> 2) & 3) != 3) { /* run 119 wild_vis_shiny: two twinkling 4-point stars beside a shiny one */
        p3dsGlyphTex(); G3_Color(GX_RGB(31, 31, 20));
        for (int k = 0; k < 2; k++) { const int ph = (int)((anim >> 3) + k * 2) % 4; if (ph == 3) continue;
            const fx16 cx = (fx16)(k ? -hw * 5 / 8 : hw * 5 / 8), cy = (fx16)(k ? hw / 4 : hw * 3 / 4), z = FX16_ONE / 8;
            const fx16 L = (fx16)(FX16_ONE * (2 + ph * 2) / 16), T = FX16_ONE / 16;
            G3_Begin(GX_BEGIN_QUADS);
            G3_Vtx(cx - L, cy + T, z); G3_Vtx(cx - L, cy - T, z); G3_Vtx(cx + L, cy - T, z); G3_Vtx(cx + L, cy + T, z);
            G3_Vtx(cx - T, cy + L, z); G3_Vtx(cx - T, cy - L, z); G3_Vtx(cx + T, cy - L, z); G3_Vtx(cx + T, cy + L, z);
            G3_End(); }
        G3_Color(GX_RGB(31, 31, 31));
    }
    if (w->vanish <= 0) {
        if (w->sleep) p3dsGlyph(P3DS_GL_ZZ, hw, anim);
        else if (w->glyphT > 0) p3dsGlyph(w->glyph, hw, anim);
    }
    G3_PopMtx(1);
}
extern unsigned long long svcGetSystemTick(void); /* libctru (svc.h is not included here) */
static int p3dsNpcAt(FieldSystem *fieldSystem, MapObject *pl, int x, int z)
{
    MapObject *o; int idx = 0;
    while (MapObjectMan_FindObjectWithStatus(fieldSystem->mapObjMan, &o, &idx, MAP_OBJ_STATUS_0)) {
        if (o == pl || MapObject_IsHidden(o)) continue;
        if (MapObject_GetX(o) == x && MapObject_GetZ(o) == z) return 1; }
    return 0;
}
/* another wild stands on (or is still stepping off) x,z */
static int p3dsWildAt(int self, int x, int z)
{
    for (int i = 0; i < 4; i++) { const P3DSWild *o = &p3dsWild[i]; if (i == self || !o->on) continue;
        if ((o->x == x && o->z == z) || (o->t < 16 && o->fx == x && o->fz == z)) return 1; }
    return 0;
}
static int p3dsWildFree(FieldSystem *fieldSystem, MapObject *pl, int self, int x, int z)
{
    return P3DS_WildGrassTile(fieldSystem, x, z) && !p3dsWildAt(self, x, z) && !p3dsNpcAt(fieldSystem, pl, x, z);
}
static void p3dsWildStep(P3DSWild *w, int d)
{
    w->fx = w->x; w->fz = w->z; w->x += d == 2 ? -1 : d == 3 ? 1 : 0; w->z += d == 0 ? -1 : d == 1 ? 1 : 0; w->t = 0; w->dir = d; w->steps++;
}
static int p3dsDX(int d) { return d == 2 ? -1 : d == 3 ? 1 : 0; }
static int p3dsDZ(int d) { return d == 0 ? -1 : d == 1 ? 1 : 0; }
/* direction from a to b along the longer axis (0 up, 1 down, 2 left, 3 right) */
static int p3dsDirTo(int ax, int az, int bx, int bz)
{
    const int dx = bx - ax, dz = bz - az;
    if ((dx < 0 ? -dx : dx) >= (dz < 0 ? -dz : dz)) return dx < 0 ? 2 : 3;
    return dz < 0 ? 0 : 1;
}
/* step towards (sign 1) or away from (sign -1) the player; the other axis when the first is blocked. 1 = stepped */
static int p3dsWildToward(FieldSystem *fieldSystem, MapObject *pl, int i, int px, int pz, int sign, int ontoPlayer)
{
    P3DSWild *w = &p3dsWild[i];
    const int dx = (px - w->x) * sign, dz = (pz - w->z) * sign;
    int d1 = (dx < 0 ? -dx : dx) >= (dz < 0 ? -dz : dz) ? (dx < 0 ? 2 : 3) : (dz < 0 ? 0 : 1);
    int d2 = d1 >= 2 ? (dz < 0 ? 0 : 1) : (dx < 0 ? 2 : 3);
    for (int k = 0; k < 2; k++) { const int d = k ? d2 : d1, nx = w->x + p3dsDX(d), nz = w->z + p3dsDZ(d);
        if (nx == px && nz == pz) { if (ontoPlayer && P3DS_WildGrassTile(fieldSystem, nx, nz)) { p3dsWildStep(w, d); return 1; } w->dir = d; return 0; }
        if (p3dsWildFree(fieldSystem, pl, i, nx, nz)) { p3dsWildStep(w, d); return 1; } }
    return 0;
}
/* load a wild into slot i at tx,tz (sprite species `show`, 0 = its own). 1 = loaded */
static int p3dsWildSpawn(int i, int sp, int lv, int tx, int tz, int show, unsigned r)
{
    P3DSWild *w = &p3dsWild[i]; u64 t0 = svcGetSystemTick();
    const int spr = P3DS_FollowerSprite(show ? show : sp, 0, 0);
    memset(w, 0, sizeof *w);
    w->w = spr >= 0 ? P3DS_WildLoad(i + 1, spr, 0) : 0; if (!w->w) return 0;
    w->on = 1; w->sp = sp; w->lv = lv; w->x = w->fx = tx; w->z = w->fz = tz; w->t = 16; w->timer = 40 + (int)(r % 50); w->dir = 1; w->show = show;
    w->quirk = (int)((r >> 19) % 3); w->curious = ((r >> 23) % 3) == 0; w->cryT = 300 + (int)((r >> 9) % 900);
    PSPNativeMemLog("[WILD] slot %d load species %d lv %d at %d,%d (%u us)", i + 1, sp, lv, tx, tz, (unsigned)((svcGetSystemTick() - t0) / 268));
    return 1;
}
/* the alive state shared by the wild and ambient code */
static unsigned p3dsLifeRng = 0x2545F491u;
static unsigned p3dsLifeRand(unsigned n) { p3dsLifeRng ^= p3dsLifeRng << 13; p3dsLifeRng ^= p3dsLifeRng >> 17; p3dsLifeRng ^= p3dsLifeRng << 5; return n ? p3dsLifeRng % n : 0; }
static int p3dsWishT; /* 0303: a wished-on shooting star: the next spawn is a Clefairy (or a Cleffa) */
static int p3dsParadeT; /* 0303: frames left of a parade */
/* 0301/0304: what spawns: a wish first, a swarm most of the time, then a pick that fits the weather and the hour */
static int p3dsAlivePick(FieldSystem *fieldSystem, unsigned r, int *sp, int *lv)
{
    if (!P3DS_WildPick(fieldSystem, r, sp, lv)) return 0;
    if (p3dsWishT > 0) { p3dsWishT = 0; *sp = *lv < 12 ? 173 : 35; PSPNativeMemLog("[WILD] the wish comes true: species %d lv %d", *sp, *lv); return 1; }
    { const int g = p3dsTownLife(4) ? p3dsFestivalGuest(r >> 3) : 0; /* 0311: a festival guest, one in three */
      if (g && (r >> 13) % 3 == 0) { *sp = g; PSPNativeMemLog("[WILD] festival guest species %d lv %d", g, *lv); return 1; } }
    const int sw = P3DS_WildSwarmSpecies(fieldSystem);
    if (sw && (r >> 11) % 10 < 6) { *sp = sw; return 1; } /* 0301: a swarm fills most spawns */
    const int weather = P3DS_AmbientRenderWeather(fieldSystem, FieldOverworldState_GetWeather(SaveData_GetFieldOverworldState(fieldSystem->saveData)));
    const int tod = GetTimeOfDay(), night = tod == TIMEOFDAY_NIGHT || tod == TIMEOFDAY_LATE_NIGHT;
    int want = -1, want2 = -1;
    if (weather == OVERWORLD_WEATHER_RAINING || weather == OVERWORLD_WEATHER_HEAVY_RAIN || weather == OVERWORLD_WEATHER_THUNDERSTORM) { want = TYPE_WATER; want2 = TYPE_ELECTRIC; }
    else if (weather == OVERWORLD_WEATHER_SNOWING || weather == OVERWORLD_WEATHER_HEAVY_SNOW || weather == OVERWORLD_WEATHER_BLIZZARD) want = want2 = TYPE_ICE;
    else if (weather == OVERWORLD_WEATHER_FOG) { want = TYPE_GHOST; want2 = TYPE_PSYCHIC; }
    else if (night) { want = TYPE_DARK; want2 = TYPE_GHOST; }
    if (want < 0 || p3dsHasType(*sp, want) || p3dsHasType(*sp, want2)) return 1;
    for (int k = 1; k <= 3; k++) { int s2, l2; if (P3DS_WildPick(fieldSystem, r * 2654435761u + k * 40503u, &s2, &l2) && (p3dsHasType(s2, want) || p3dsHasType(s2, want2))) {
        PSPNativeMemLog("[WILD] weather/hour pick: species %d instead of %d", s2, *sp); *sp = s2; *lv = l2; return 1; } }
    return 1;
}
/* 0303: a parade: three or four of one species in a row crossing the grass east or west. They leave when the grass ends. */
static void p3dsParadeTry(FieldSystem *fieldSystem, MapObject *pl, int x, int z)
{
    int sp, lv; if (!P3DS_WildPick(fieldSystem, p3dsLifeRand(0xFFFFFF), &sp, &lv)) return;
    const int dir = p3dsLifeRand(2) ? 3 : 2, n = 3 + (int)p3dsLifeRand(2);
    for (int tries = 0; tries < 6; tries++) {
        const int row = z + ((int)p3dsLifeRand(2) ? 1 : -1) * (3 + (int)p3dsLifeRand(3)), x0 = x + (dir == 3 ? -6 : 6);
        int ok = 1; for (int k = 0; k < n && ok; k++) ok = p3dsWildFree(fieldSystem, pl, -1, x0 - p3dsDX(dir) * k, row);
        if (!ok) continue;
        int got = 0; for (int k = 0; k < n; k++) for (int i = 0; i < 4; i++) if (!p3dsWild[i].on) {
            if (p3dsWildSpawn(i, sp, lv, x0 - p3dsDX(dir) * k, row, 0, p3dsLifeRand(0xFFFFFFFF))) { p3dsWild[i].parade = dir + 1; p3dsWild[i].dir = dir; p3dsWild[i].timer = 24 + k * 6; got++; } break; }
        if (got) { p3dsParadeT = 1200; PSPNativeMemLog("[WILD] a parade of %d species %d heads %s on row %d", got, sp, dir == 3 ? "east" : "west", row); }
        return;
    }
}
/* 0301-0305: one wild's own behaviour (not stepping, not boxed in). 1 = it decided this frame (or was removed) */
static int p3dsAliveMove(FieldSystem *fieldSystem, MapObject *pl, int i, int x, int z, int dist2, int moved, int still, unsigned anim)
{
    P3DSWild *w = &p3dsWild[i];
    const int tod = GetTimeOfDay(), day = tod == TIMEOFDAY_MORNING || tod == TIMEOFDAY_DAY, night = tod == TIMEOFDAY_NIGHT || tod == TIMEOFDAY_LATE_NIGHT;
    if (w->vanish > 0) { /* fading out: a teleport, a dig, a disguise dropping, leaving */
        if (--w->vanish > 0) return 1;
        if (w->vanishKind == 2) { /* Ditto drops the disguise */
            const int spr = P3DS_FollowerSprite(w->sp, 0, 0); const int sz = spr >= 0 ? P3DS_WildLoad(i + 1, spr, 0) : 0;
            if (sz) { w->w = sz; w->show = 0; w->glyph = P3DS_GL_BANG; w->glyphT = 45; PSPNativeMemLog("[WILD] slot %d: the disguise drops, it is a Ditto", i + 1); return 1; }
        }
        if (w->vanishKind == 3) { /* Abra teleports 4..7 tiles away */
            for (int k = 0; k < 8; k++) { const int tx = x + (int)p3dsLifeRand(15) - 7, tz = z + (int)p3dsLifeRand(11) - 5, dd = (tx - x) * (tx - x) + (tz - z) * (tz - z);
                if (dd >= 16 && dd <= 49 && p3dsWildFree(fieldSystem, pl, i, tx, tz)) { w->x = w->fx = tx; w->z = w->fz = tz; w->t = 16; w->special = 300; PSPNativeMemLog("[WILD] slot %d Abra teleports to %d,%d", i + 1, tx, tz); return 1; } }
        }
        PSPNativeMemLog("[WILD] slot %d species %d is gone (%s)", i + 1, w->sp, w->vanishKind == 1 ? "dug away" : "left");
        p3dsWildKill(i); return 1;
    }
    /* 0301 noticing: within 3 tiles the first time: "!" (or "?" for Psyduck / Slowpoke / Slowbro), then it sizes up your lead */
    if (!w->noticed && dist2 <= 9 && !w->parade && !w->sleep && !w->kin && !w->dex) {
        w->noticed = 1; w->drinkT = 0;
        if (w->sp != 185 && w->sp != 438 && !w->show) { w->glyph = p3dsDazed(w->sp) ? P3DS_GL_QUESTION : P3DS_GL_BANG; w->glyphT = 45; w->dir = p3dsDirTo(w->x, w->z, x, z); }
        if (w->shiny) P3DS_FolReact(P3DS_GL_BANG, 120, 1, w->x, w->z); /* 0302: the partner spots a shiny */
        int llv = 0; const int lsp = P3DS_WildLeadInfo(fieldSystem, &llv);
        if (lsp > 0 && !w->show && !p3dsDazed(w->sp) && w->sp != 143) {
            if (lsp == w->sp) { w->mood = 1; w->hop = 16; P3DS_FolReact(P3DS_GL_HEART, 90, 1, w->x, w->z); PSPNativeMemLog("[WILD] slot %d species %d sees one of its own kind with you and comes over", i + 1, w->sp); }
            else if (!w->shiny && (llv >= w->lv + 25 || (llv >= w->lv + 15 && p3dsLifeRand(2) == 0))) { w->mood = 2; PSPNativeMemLog("[WILD] slot %d species %d lv %d backs off from your lv %d lead", i + 1, w->sp, w->lv, llv); }
            else if ((w->lv >= llv + 5 && p3dsLifeRand(2) == 0) || ((w->sp == 21 || w->sp == 22) && llv < w->lv + 15)) { w->mood = 3; PSPNativeMemLog("[WILD] slot %d species %d lv %d charges your lv %d lead", i + 1, w->sp, w->lv, llv); }
        }
        return 1;
    }
    if (w->sleep) { if (w->sleep < 100000 && --w->sleep == 0) PSPNativeMemLog("[WILD] slot %d species %d wakes up", i + 1, w->sp); return 1; }
    if (w->drinkT > 0) { w->drinkT--; return 1; }
    /* 0303: the lost young calls until you come near, then its parent comes for it and they leave together */
    if (w->young && !w->kin) {
        if (--w->special <= 0) { w->special = 210; w->glyph = P3DS_GL_QUESTION; w->glyphT = 40;
            if (dist2 <= 49 && !Sound_IsPokemonCryPlaying()) Sound_PlayPokemonCryEx(POKECRY_NORMAL, (u16)w->sp, 0, 70, HEAP_ID_FIELD2, 0); }
        if (dist2 <= 4) {
            const int d = p3dsDirTo(x, z, w->x, w->z); int j;
            for (j = 0; j < 4 && p3dsWild[j].on; j++) ;
            for (int k = 4; j < 4 && k >= 3; k--) { const int tx = w->x + p3dsDX(d) * k, tz = w->z + p3dsDZ(d) * k;
                if (p3dsWildFree(fieldSystem, pl, -1, tx, tz) && p3dsWildSpawn(j, w->sp, w->lv + 6 + (int)p3dsLifeRand(6), tx, tz, 0, p3dsLifeRand(0xFFFFFFFF))) {
                    P3DSWild *p = &p3dsWild[j]; p->kin = i + 1; p->noticed = 1; p->mood = 4; p->glyph = P3DS_GL_BANG; p->glyphT = 45; p->dir = p3dsDirTo(tx, tz, w->x, w->z); p->timer = 40;
                    w->kin = j + 1; w->mood = 4; w->timer = 50; w->hop = 16; P3DS_FolReact(P3DS_GL_HEART, 90, 1, w->x, w->z);
                    PSPNativeMemLog("[WILD] slot %d's parent (slot %d, lv %d) comes for it; they leave together", i + 1, j + 1, p->lv); return 1; } }
            w->kin = -1; w->mood = 4; w->timer = 30; PSPNativeMemLog("[WILD] slot %d young one runs off", i + 1); return 1;
        }
        if (--w->timer <= 0) { w->timer = 60 + (int)p3dsLifeRand(40); w->dir = (int)p3dsLifeRand(4); } /* it turns about, looking */
        return 1;
    }
    /* moods: 1 comes over, 2 backs off, 3 charges, 4 leaves (a parent and its young, a tag-along done) */
    if (w->mood) {
        if (--w->timer > 0) return 1;
        if (w->mood == 1) { w->timer = 24; if (dist2 <= 1) { w->dir = p3dsDirTo(w->x, w->z, x, z); if (!w->glyphT && p3dsLifeRand(4) == 0) { w->glyph = P3DS_GL_HEART; w->glyphT = 60; } } else p3dsWildToward(fieldSystem, pl, i, x, z, 1, 0); return 1; }
        if (w->mood == 3) { w->timer = 14; if (!p3dsWildToward(fieldSystem, pl, i, x, z, 1, 1) && dist2 <= 1) { w->mood = 0; PSPNativeMemLog("[WILD] slot %d species %d gives up the charge", i + 1, w->sp); } return 1; }
        w->timer = w->mood == 2 ? 18 : 22;
        if (dist2 > 81 || w->steps > 10 || !p3dsWildToward(fieldSystem, pl, i, x, z, -1, 0)) { w->vanish = 24; w->vanishKind = 0; }
        return 1;
    }
    /* 0303: parade members walk on in a row; when the grass ends they slip into it */
    if (w->parade) {
        if (--w->timer > 0) return 1; w->timer = 22;
        const int d = w->parade - 1, nx = w->x + p3dsDX(d), nz = w->z + p3dsDZ(d);
        if ((nx != x || nz != z) && p3dsWildFree(fieldSystem, pl, i, nx, nz) && w->steps < 16) p3dsWildStep(w, d); else { w->vanish = 24; w->vanishKind = 0; }
        return 1;
    }
    /* 0303: a curious one that you walk up to tags along for a few steps, then wanders off */
    if (w->curious && w->tagN == 0 && moved && dist2 <= 2) { w->tagN = 6 + (int)p3dsLifeRand(9); w->glyph = P3DS_GL_HEART; w->glyphT = 40; PSPNativeMemLog("[WILD] slot %d species %d tags along for %d steps", i + 1, w->sp, w->tagN); }
    if (w->tagN > 0) {
        if (--w->timer > 0) return 1; w->timer = 16;
        if (dist2 > 2) { if (p3dsWildToward(fieldSystem, pl, i, x, z, 1, 0) && --w->tagN == 0) { w->tagN = -1; w->curious = 0; w->mood = 4; w->steps = 0; w->glyph = P3DS_GL_DOTS; w->glyphT = 50; PSPNativeMemLog("[WILD] slot %d species %d wanders off", i + 1, w->sp); } }
        else w->dir = p3dsDirTo(w->x, w->z, x, z);
        if (dist2 > 49) w->tagN = -1;
        return 1;
    }
    /* 0304 / 0305 species lore */
    switch (w->sp) {
    case 143: w->sleep = 1 << 20; return 1; /* Snorlax: asleep */
    case 185: case 438: if (dist2 <= 16) return 1; break; /* Sudowoodo / Bonsly: still as a tree while you are near */
    case 177: case 178: if (day) { w->dir = 1; return 1; } break; /* Natu / Xatu: staring at the sun */
    case 63: if (moved && dist2 <= 4 && w->special <= 0) { w->vanish = 20; w->vanishKind = 3; return 1; } if (w->special > 0) w->special--; break; /* Abra teleports */
    case 50: case 51: if (dist2 <= 9 && w->noticed) { w->vanish = 30; w->vanishKind = 1; return 1; } break; /* Diglett / Dugtrio dig away */
    case 132: if (w->show && dist2 <= 4) { w->vanish = 20; w->vanishKind = 2; return 1; } break; /* Ditto */
    case 163: case 164: if (night && dist2 <= 49) { RTCDate dt; RTCTime tm; GetCurrentDateTime(&dt, &tm); /* Hoothoot / Noctowl hoot on the hour */
            if (tm.minute == 0 && w->special != (int)tm.hour + 1 && !Sound_IsPokemonCryPlaying()) { w->special = (int)tm.hour + 1; w->glyph = P3DS_GL_NOTES; w->glyphT = 90;
                Sound_PlayPokemonCryEx(POKECRY_NORMAL, (u16)w->sp, 0, 100, HEAP_ID_FIELD2, 0); PSPNativeMemLog("[WILD] slot %d hoots at %u o'clock", i + 1, (unsigned)tm.hour); } } break;
    case 39: case 40: case 174: if (dist2 <= 36 && --w->special <= 0) { w->special = 1200 + (int)p3dsLifeRand(800); w->glyph = P3DS_GL_NOTES; w->glyphT = 120; /* Jigglypuff sings */
            for (int k = 0; k < 4; k++) { P3DSWild *o = &p3dsWild[k]; const int dx = o->x - w->x, dz = o->z - w->z;
                if (k != i && o->on && !o->parade && !o->sleep && dx * dx + dz * dz <= 16) { o->sleep = 900; o->mood = 0; o->tagN = 0; PSPNativeMemLog("[WILD] slot %d falls asleep to the song", k + 1); } }
            PSPNativeMemLog("[WILD] slot %d sings", i + 1); return 1; } break;
    case 25: case 26: case 172: case 417: if (--w->special <= 0) { w->special = 300 + (int)p3dsLifeRand(300); w->glyph = P3DS_GL_SPARK; w->glyphT = 40; } break; /* cheeks spark */
    default: break;
    }
    if (p3dsDazed(w->sp) && --w->special <= 0) { w->special = 400 + (int)p3dsLifeRand(400); w->glyph = P3DS_GL_QUESTION; w->glyphT = 50; }
    /* 0302: an unaware land wild next to water stops to drink (Slowpoke dangles its tail in it for a long while) */
    if (!w->noticed && w->timer <= 1 && p3dsLifeRand(4) == 0) {
        for (int d = 0; d < 4; d++) if (P3DS_WildWaterTile(fieldSystem, w->x + p3dsDX(d), w->z + p3dsDZ(d))) {
            w->dir = d; w->drinkT = w->sp == 79 ? 420 + (int)p3dsLifeRand(300) : 100 + (int)p3dsLifeRand(60); w->timer = 40; PSPNativeMemLog("[WILD] slot %d species %d drinks", i + 1, w->sp); return 1; }
    }
    if ((w->sp == 193 || w->sp == 469) && w->timer > 18) w->timer = 10 + (int)p3dsLifeRand(10); /* Yanma darts about */
    if (p3dsDazed(w->sp) && w->timer == 1 && p3dsLifeRand(2)) { w->timer = 60; return 1; } /* dazed ones dawdle */
    (void)still;
    return 0;
}
/* SoulSilver 0319 Weather look (weather_fx, L+R+Y > LOOK, default NEW), ported 2026-12-29: a soft rainbow (needs Wild Pokemon behave, as the
   old one) and seasonal particles on clear days (petals in spring, seed fluff in summer, leaves in autumn, flakes in the northern
   highlands in winter; needs Ambient weather). CLASSIC: the old rainbow and no particles, as before. Untextured, a few dozen small
   draws, both eyes and the wide sides see the same world positions. Pictures only, nothing saved. */
extern int P3DS_WeatherFxCfg(void);
static int p3dsBowDouble; /* a faint second bow, one rainbow in three */
enum { SEASON_SPRING, SEASON_SUMMER, SEASON_AUTUMN, SEASON_WINTER };
static int p3dsBowT; /* 0305: frames left of the rainbow */
static const s16 kP3dsFxSinQ[65] = {
    0, 101, 201, 301, 401, 501, 601, 700, 799, 897, 995, 1092, 1189, 1285, 1380, 1474, 1567, 1660, 1751, 1842, 1931, 2019,
    2106, 2191, 2276, 2359, 2440, 2520, 2598, 2675, 2751, 2824, 2896, 2967, 3035, 3102, 3166, 3229, 3290, 3349, 3406, 3461,
    3513, 3564, 3612, 3659, 3703, 3745, 3784, 3822, 3857, 3889, 3920, 3948, 3973, 3996, 4017, 4036, 4052, 4065, 4076, 4085,
    4091, 4095, 4096
};
// sine of a / 256 of a turn, in 1/4096
static s32 p3dsFxSin(int a) {
    a &= 255;
    if (a < 64) return kP3dsFxSinQ[a];
    if (a < 128) return kP3dsFxSinQ[128 - a];
    if (a < 192) return -kP3dsFxSinQ[a - 128];
    return -kP3dsFxSinQ[256 - a];
}
static s32 p3dsFxCos(int a) {
    return p3dsFxSin(a + 64);
}
// a colour at num / 32 of its brightness (num above 32 lightens toward white)
static GXRgb p3dsFxShade(GXRgb c, int num) {
    int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
    if (num <= 32) {
        r = r * num / 32;
        g = g * num / 32;
        b = b * num / 32;
    } else {
        int k = num - 32 > 32 ? 32 : num - 32;
        r += (31 - r) * k / 32;
        g += (31 - g) * k / 32;
        b += (31 - b) * k / 32;
    }
    return GX_RGB(r, g, b);
}
// one vertex at (x, y) in fx16, squeezed to sx / 4096 across, turned by (co, si) / 4096
static void p3dsFxVtx(s32 x, s32 y, s32 sx, s32 co, s32 si) {
    x = x * sx / 4096;
    G3_Vtx((fx16)((x * co - y * si) / 4096), (fx16)((x * si + y * co) / 4096), 0);
}
static int p3dsFxSmooth(int t) { // 0..4096 -> eased 0..4096
    if (t <= 0) return 0;
    if (t >= 4096) return 4096;
    return (int)(((s64)t * t / 4096) * (3 * 4096 - 2 * t) / 4096);
}

// One ring of the rainbow: n Gouraud strips between radii r[0] (outside) .. r[n] (inside), coloured col[0..n],
// each strip with its own weight (alpha). The 16 segments go in 10 groups (single ones near the feet, which fade
// out step by step); every (strip, group) is its own small draw (at most 18 vertices) with its own matrix (a 1/4096
// step in depth), so the 60 fps in-between pairs each one and none of them moves its camera estimate.
static void p3dsRainbowRing(int n, const s16 *r, const GXRgb *col, const u8 *w, int peak) {
    static const u8 kFeet[10] = { 4, 8, 12, 15, 16, 16, 15, 12, 8, 4 };
    static const u8 kFirst[11] = { 0, 1, 2, 3, 6, 8, 10, 13, 14, 15, 16 };
    for (int s = 0; s < n; s++) {
        for (int g = 0; g < 10; g++) {
            int a = (peak * w[s] / 32) * kFeet[g] / 16 / 4096; // peak is alpha in 1/4096
            if (a < 1) a = 1;
            if (a > 30) a = 30;
            G3_Translate(0, 0, 1); // a new matrix: ends the draw before this one
            G3_PolygonAttr(GX_LIGHTMASK_NONE, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 7, a, GX_POLYGON_ATTR_MISC_FOG);
            G3_Begin(GX_BEGIN_QUADS);
            for (int k = kFirst[g]; k < kFirst[g + 1]; k++) {
                s32 c0 = p3dsFxCos(k * 8), s0 = p3dsFxSin(k * 8), c1 = p3dsFxCos(k * 8 + 8), s1 = p3dsFxSin(k * 8 + 8);
                s32 ro = r[s], ri = r[s + 1]; // pixels; G3_Scale(32) below, so a vertex is r * cos / 32
                G3_Color(col[s]);
                G3_Vtx((fx16)(ro * c0 / 32), (fx16)(ro * s0 / 32), 0);
                G3_Color(col[s + 1]);
                G3_Vtx((fx16)(ri * c0 / 32), (fx16)(ri * s0 / 32), 0);
                G3_Vtx((fx16)(ri * c1 / 32), (fx16)(ri * s1 / 32), 0);
                G3_Color(col[s]);
                G3_Vtx((fx16)(ro * c1 / 32), (fx16)(ro * s1 / 32), 0);
            }
            G3_End();
        }
    }
}

// 0319: the soft rainbow. Same place and timing as 0305 (an arc 9 tiles north of the player, 1800 frames),
// smooth: 16 segments, colours blended across the band, soft outer and inner edges, the feet
// fading into the ground, a slow fade in and out, and sometimes a faint second bow with the colours reversed.
// 70 small draws (110 with the second bow), the 0305 one was 6.
static void p3dsRainbowSoftDraw(const VecFx32 *v) {
    static const s16 kR[8] = { 118, 114, 110, 106, 102, 98, 94, 90 };
    static const GXRgb kCol[8] = { GX_RGB(24, 4, 10), GX_RGB(31, 6, 6), GX_RGB(31, 17, 3), GX_RGB(31, 29, 7),
        GX_RGB(9, 28, 9), GX_RGB(5, 19, 31), GX_RGB(13, 8, 30), GX_RGB(22, 11, 30) };
    static const u8 kW[7] = { 12, 26, 32, 32, 32, 26, 15 };
    static const s16 kR2[5] = { 148, 143, 138, 133, 128 };
    static const GXRgb kCol2[5] = { GX_RGB(22, 11, 30), GX_RGB(5, 19, 31), GX_RGB(9, 28, 9), GX_RGB(31, 22, 5), GX_RGB(31, 6, 6) };
    static const u8 kW2[4] = { 8, 11, 11, 8 };
    int t = p3dsBowT, age = 1800 - t;
    int env = p3dsFxSmooth(age * 4096 / 300) * p3dsFxSmooth(t * 4096 / 450) / 4096;
    int peak = 14 * env; // in 1/4096
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_PushMtx();
    G3_Identity();
    G3_Translate(v->x, v->y, v->z);
    G3_Scale(32 * FX32_ONE, 32 * FX32_ONE, 32 * FX32_ONE);
    G3_TexImageParam(GX_TEXFMT_NONE, GX_TEXGEN_NONE, GX_TEXSIZE_S8, GX_TEXSIZE_T8, GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_USE, 0);
    if (p3dsBowDouble) {
        p3dsRainbowRing(4, kR2, kCol2, kW2, peak);
    }
    p3dsRainbowRing(7, kR, kCol, kW, peak);
    G3_Color(GX_RGB(31, 31, 31));
    G3_PopMtx(1);
}
static unsigned p3dsSeasonCalls; /* every call; a gap means the scene was left */
static void p3dsSeasonParticlesSoft(FieldSystem *fieldSystem, int season, int map) {
    enum { MAX_PARTICLES = 9, LIFE = 168 };
    static VecFx32 origin[MAX_PARTICLES];
    static u32 seedOf[MAX_PARTICLES];
    static unsigned frame, lastCall;
    static int lastMap = -1, lastSeason = -1;
    static const GXRgb kPetal[2][3] = { // tip, sides, base
        { GX_RGB(31, 28, 29), GX_RGB(31, 20, 24), GX_RGB(27, 13, 19) },
        { GX_RGB(31, 31, 31), GX_RGB(31, 25, 28), GX_RGB(29, 18, 23) }
    };
    static const GXRgb kLeaf[3] = { GX_RGB(29, 15, 4), GX_RGB(26, 7, 4), GX_RGB(30, 22, 6) };
    static const int baseCount[] = { 5, 4, 6, 6 };
    int count = baseCount[season];
    if (season == SEASON_SPRING || season == SEASON_AUTUMN) { /* more petals and leaves on the wooded routes, in Floaroma Town (spring) and Eterna City (autumn) */
        static const u16 kWood[] = { MAP_HEADER_ROUTE_203, MAP_HEADER_ROUTE_204_SOUTH, MAP_HEADER_ROUTE_204_NORTH, MAP_HEADER_ROUTE_205_NORTH, MAP_HEADER_ROUTE_212_NORTH,
            MAP_HEADER_ROUTE_214, MAP_HEADER_ROUTE_215, MAP_HEADER_ROUTE_221, MAP_HEADER_ROUTE_229, MAP_HEADER_ROUTE_230 };
        for (unsigned k = 0; k < sizeof kWood / sizeof kWood[0]; k++) if (kWood[k] == map) count = MAX_PARTICLES;
        if (map == (season == SEASON_SPRING ? MAP_HEADER_FLOAROMA_TOWN : MAP_HEADER_ETERNA_CITY)) count = MAX_PARTICLES;
    }
    const BOOL entered = map != lastMap || season != lastSeason || lastCall + 1 != p3dsSeasonCalls;
    lastCall = p3dsSeasonCalls;
    if (entered) {
        frame = 0;
        lastMap = map;
        lastSeason = season;
        PSPNativeMemLog("[WEATHER] seasonal particles season %d map %d (soft)", season, map);
    }
    const int gustPhase = (frame + (unsigned)map * 53u) % 780;
    const int gustRamp = gustPhase < 48 ? gustPhase : 96 - gustPhase;
    const fx32 gustOffset = gustRamp > 0 ? gustRamp * (FX32_ONE / 12) : 0;
    VecFx32 pv; MapObject_GetPosPtr(PlayerAvatar_GetMapObject(fieldSystem->playerAvatar), &pv); const VecFx32 *player = &pv;
    NNS_G3dGeFlushBuffer();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_TexImageParam(GX_TEXFMT_NONE, GX_TEXGEN_NONE, GX_TEXSIZE_S8, GX_TEXSIZE_T8, GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_USE, 0);
    for (int i = 0; i < count; i++) {
        unsigned phase = frame + i * (LIFE / MAX_PARTICLES);
        int age = phase % LIFE;
        if (entered || age == 0) {
            u32 seed = (phase / LIFE + i * 29u + map * 7u) * 2654435761u;
            seedOf[i] = seed;
            origin[i] = *player;
            const int across = (i % 3 - 1) * 50 - 12;
            const int depth = (i % 2 ? 32 : -32) - 4 + (i / 3 - 1) * 12;
            origin[i].x += (across + (int)((seed >> 16) % 25) - 12) * FX32_ONE;
            origin[i].z += (depth + (int)((seed >> 24) % 25) - 12) * FX32_ONE;
            origin[i].y = TerrainCollisionManager_GetHeight(fieldSystem, player->y, origin[i].x, origin[i].z, NULL);
            origin[i].y += (16 + (int)((seed >> 8) % 18)) * FX32_ONE;
        }
        const u32 seed = seedOf[i];
        const int ph = (int)(seed >> 3) & 255, variant = (int)(seed >> 11);
        // drift with the season's wind, sway side to side, fall at the season's speed
        static const s16 kDrift[4] = { 512, 384, 1024, 320 }, kFall[4] = { 400, 256, 560, 448 }; // FX32 per frame / 4096 units
        static const u8 kSwayPx[4] = { 7, 5, 9, 4 }, kSwayRate[4] = { 3, 2, 4, 2 };
        VecFx32 pos = origin[i];
        const int sway = p3dsFxSin(ph + age * kSwayRate[season]);
        pos.x += gustOffset + age * (kDrift[season] * (FX32_ONE / 4096)) + sway * kSwayPx[season] * (FX32_ONE / 4096);
        pos.z += p3dsFxCos(ph * 3 + age * kSwayRate[season]) * 3 * (FX32_ONE / 4096);
        pos.y -= age * (kFall[season] * (FX32_ONE / 4096));
        if (season == SEASON_SUMMER) {
            pos.y += p3dsFxSin(ph + age * 5) * 2 * (FX32_ONE / 4096); // fluff bobs on the air
        }
        VecFx32 camera = p3dsCam(&pos);
        // fade in and out, growing from half size
        const int edge = age < LIFE / 2 ? age : LIFE - age;
        int alpha = edge >= 20 ? 31 : 2 + edge * 29 / 20;
        int size = edge >= 20 ? 4096 : 2048 + edge * 2048 / 20;
        // turn: a slow spin, and for petals and leaves a tumble that shows the edge and then the back
        const int spinDir = (seed & 1) ? 1 : -1;
        const int spin = ph + spinDir * age * (season == SEASON_AUTUMN ? 2 : 1);
        const s32 co = p3dsFxCos(spin), si = p3dsFxSin(spin);
        s32 flip = 4096;
        if (season == SEASON_SPRING || season == SEASON_AUTUMN) {
            flip = p3dsFxCos(ph * 2 + age * (season == SEASON_AUTUMN ? 4 : 3));
        }
        const int back = flip < 0;
        s32 sx = flip < 0 ? -flip : flip;
        if (sx < 900) sx = 900; // never a zero-width sliver
        const s32 u = FX16_ONE / 16 * size / 4096; // one pixel, scaled
        G3_PushMtx();
        G3_Identity();
        G3_Translate(camera.x, camera.y, camera.z);
        G3_Scale(16 * FX32_ONE, 16 * FX32_ONE, 16 * FX32_ONE);
        G3_PolygonAttr(GX_LIGHTMASK_NONE, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, alpha, GX_POLYGON_ATTR_MISC_FOG);
        G3_Begin(GX_BEGIN_QUADS);
        if (season == SEASON_SPRING) { // a petal: a narrow base widening to a rounded tip, lighter at the tip
            const GXRgb *pc = kPetal[variant & 1];
            const int sh = back ? 27 : 32;
            G3_Color(p3dsFxShade(pc[2], sh)); // the base: a triangle (the 4th corner repeats the 1st)
            p3dsFxVtx(0, -2 * u, sx, co, si);
            G3_Color(p3dsFxShade(pc[1], sh));
            p3dsFxVtx(-2 * u, u, sx, co, si);
            p3dsFxVtx(2 * u, u, sx, co, si);
            G3_Color(p3dsFxShade(pc[2], sh));
            p3dsFxVtx(0, -2 * u, sx, co, si);
            G3_Color(p3dsFxShade(pc[1], sh)); // the rounded top, edge to edge with the base
            p3dsFxVtx(-2 * u, u, sx, co, si);
            G3_Color(p3dsFxShade(pc[0], sh));
            p3dsFxVtx(-u, 3 * u, sx, co, si);
            p3dsFxVtx(u, 3 * u, sx, co, si);
            G3_Color(p3dsFxShade(pc[1], sh));
            p3dsFxVtx(2 * u, u, sx, co, si);
        } else if (season == SEASON_AUTUMN) { // a leaf: two halves, one in shadow, a dark stem line down the middle
            const GXRgb lc = kLeaf[variant % 3];
            const int sh = back ? 22 : 32;
            G3_Color(p3dsFxShade(lc, sh + 4));
            p3dsFxVtx(0, 4 * u, sx, co, si);
            G3_Color(p3dsFxShade(lc, sh + 8));
            p3dsFxVtx(-3 * u, u, sx, co, si);
            G3_Color(p3dsFxShade(lc, sh - 10));
            p3dsFxVtx(0, -3 * u, sx, co, si);
            G3_Color(p3dsFxShade(lc, sh - 6));
            p3dsFxVtx(0, 0, sx, co, si);
            G3_Color(p3dsFxShade(lc, sh - 4));
            p3dsFxVtx(0, 4 * u, sx, co, si);
            G3_Color(p3dsFxShade(lc, sh - 6));
            p3dsFxVtx(0, 0, sx, co, si);
            G3_Color(p3dsFxShade(lc, sh - 10));
            p3dsFxVtx(0, -3 * u, sx, co, si);
            G3_Color(p3dsFxShade(lc, sh - 12));
            p3dsFxVtx(3 * u, u, sx, co, si);
            G3_Color(p3dsFxShade(lc, sh - 14));
            p3dsFxVtx(-u / 3, -3 * u, sx, co, si); // the stem
            p3dsFxVtx(u / 3, -3 * u, sx, co, si);
            p3dsFxVtx(u / 3, -5 * u, sx, co, si);
            p3dsFxVtx(-u / 3, -5 * u, sx, co, si);
        } else if (season == SEASON_SUMMER) { // seed fluff: a small beige seed with a soft white tuft
            G3_Color(GX_RGB(31, 31, 30));
            p3dsFxVtx(-3 * u, u / 2, 4096, co, si);
            p3dsFxVtx(3 * u, u / 2, 4096, co, si);
            G3_Color(GX_RGB(28, 28, 24));
            p3dsFxVtx(3 * u, -u / 2, 4096, co, si);
            p3dsFxVtx(-3 * u, -u / 2, 4096, co, si);
            G3_Color(GX_RGB(31, 31, 30));
            p3dsFxVtx(-u / 2, 3 * u, 4096, co, si);
            p3dsFxVtx(u / 2, 3 * u, 4096, co, si);
            G3_Color(GX_RGB(28, 28, 24));
            p3dsFxVtx(u / 2, -3 * u, 4096, co, si);
            p3dsFxVtx(-u / 2, -3 * u, 4096, co, si);
            G3_Color(GX_RGB(25, 22, 14));
            p3dsFxVtx(0, u, 4096, co, si);
            p3dsFxVtx(-u, 0, 4096, co, si);
            p3dsFxVtx(0, -u, 4096, co, si);
            p3dsFxVtx(u, 0, 4096, co, si);
        } else { // a snowflake: three crossing bars, white at one end and pale blue at the other (light from one side)
            for (int k = 0; k < 3; k++) {
                const s32 bc = p3dsFxCos(spin + k * 43), bs = p3dsFxSin(spin + k * 43); // 43/256 ~ a sixth of a turn
                const s32 L = 3 * u, W = u / 2 + 1;
                G3_Color(GX_RGB(23, 27, 31));
                G3_Vtx((fx16)((-L * bc - (-W) * bs) / 4096), (fx16)((-L * bs + (-W) * bc) / 4096), 0);
                G3_Color(GX_RGB(31, 31, 31));
                G3_Vtx((fx16)((L * bc - (-W) * bs) / 4096), (fx16)((L * bs + (-W) * bc) / 4096), 0);
                G3_Vtx((fx16)((L * bc - W * bs) / 4096), (fx16)((L * bs + W * bc) / 4096), 0);
                G3_Color(GX_RGB(23, 27, 31));
                G3_Vtx((fx16)((-L * bc - W * bs) / 4096), (fx16)((-L * bs + W * bc) / 4096), 0);
            }
        }
        G3_End();
        G3_PopMtx(1);
    }
    G3_Color(GX_RGB(31, 31, 31));
    frame++;
}
/* 0261/0319: once per field frame (P3DS_FollowerFrame) */
static void p3dsSeasonFrame(FieldSystem *fieldSystem)
{
    static int day = -1, t;
    p3dsSeasonCalls++;
    if (!P3DS_WeatherFxCfg() || !fieldSystem || !fieldSystem->location || !fieldSystem->playerAvatar || !fieldSystem->saveData || !fieldSystem->unk_04 || !fieldSystem->unk_04->unk_0C) return;
    static int amb; if (day < 0 || ++t >= 60) { t = 0; day = p3dsSeasonDay(NULL); amb = P3DS_CfgInt("ambient_weather", 0) != 0; }
    const int map = fieldSystem->location->mapHeaderID, season = p3dsSeason(day);
    if (!amb || !p3dsAmbientOutdoor(map) || (season == SEASON_WINTER && !p3dsSeasonHighland(map))) return;
    if (!PlayerAvatar_GetMapObject(fieldSystem->playerAvatar)) return;
    if (FieldOverworldState_GetWeather(SaveData_GetFieldOverworldState(fieldSystem->saveData)) != OVERWORLD_WEATHER_CLEAR
        || ov5_021D5FE0(fieldSystem->unk_04->unk_0C) != OVERWORLD_WEATHER_CLEAR) return;
    p3dsSeasonParticlesSoft(fieldSystem, season, map);
}
/* ---- 0301/0302/0303/0305 around the player: flyers, a drifting ghost, fish rings, eyes, shooting stars, a rainbow ---- */
typedef struct { int on, sp, w, t, life, x0, z0, dir, h, kind; } P3DSFly;
static P3DSFly p3dsFly[2]; /* 0 = bug or bird (texture slot 5), 1 = ghost (slot 6) */
static int p3dsRipX, p3dsRipZ, p3dsRipT, p3dsEyeX, p3dsEyeZ, p3dsEyeT, p3dsStarX, p3dsStarZ, p3dsStarT, p3dsStarDir, p3dsWasRain;
static void p3dsFlyKill(int k) { if (p3dsFly[k].on) { P3DS_WildFree(5 + k); PSPNativeMemLog("[LIFE] %s species %d gone", k ? "ghost" : "flyer", p3dsFly[k].sp); } p3dsFly[k].on = 0; }
static void p3dsLifeReset(void) { p3dsFlyKill(0); p3dsFlyKill(1); p3dsRipT = p3dsEyeT = p3dsStarT = 0; p3dsParadeT = 0; }
static int p3dsSpooky(int map)
{
    return map == MAP_HEADER_ROUTE_209 || map == MAP_HEADER_ETERNA_FOREST || map == MAP_HEADER_ROUTE_210_SOUTH || map == MAP_HEADER_OLD_CHATEAU
        || map == MAP_HEADER_ROUTE_209_LOST_TOWER_1F || map == MAP_HEADER_ROUTE_209_LOST_TOWER_2F || map == MAP_HEADER_ROUTE_209_LOST_TOWER_3F;
}
/* 0301: the flyer: bugs in spring and summer (fireflies on summer nights, a few in autumn), else a bird; never in rain or snow */
static int p3dsFlyPick(FieldSystem *fieldSystem, int night, int season)
{
    static const u16 kBug[] = { 12, 15, 165, 166, 193, 267, 269, 313, 314, 414, 415, 416 };
    for (int tries = 0; tries < 4; tries++) { int sp, lv; if (!P3DS_WildPick(fieldSystem, p3dsLifeRand(0xFFFFFF), &sp, &lv)) break; /* the area's own bug flyers first */
        for (unsigned k = 0; k < sizeof kBug / sizeof kBug[0]; k++) if (kBug[k] == sp && (!night || sp == 313 || sp == 314)) return sp; }
    const unsigned odds = season == 3 ? 0 : season == 2 ? 6 : 2;
    if (odds && p3dsLifeRand(odds) == 0) {
        if (night) return season == 1 ? (p3dsLifeRand(2) ? 313 : 314) : 0;
        static const u16 kDay[] = { 12, 267, 267, 193, 165, 414 }; return kDay[p3dsLifeRand(6)];
    }
    if (night) return p3dsLifeRand(2) ? 163 : 0; /* Hoothoot */
    static const u16 kBird[] = { 396, 396, 397, 441, 278 }; return kBird[p3dsLifeRand(5)]; /* Starly, Staravia, Chatot, Wingull */
}
static void p3dsLifeTick(FieldSystem *fieldSystem, MapObject *pl, int x, int z)
{
    const int map = fieldSystem->location->mapHeaderID, outdoor = MapHeader_IsOutdoors(map);
    const int tod = GetTimeOfDay(), night = tod == TIMEOFDAY_NIGHT || tod == TIMEOFDAY_LATE_NIGHT;
    const int weather = P3DS_AmbientRenderWeather(fieldSystem, FieldOverworldState_GetWeather(SaveData_GetFieldOverworldState(fieldSystem->saveData)));
    const int rain = weather == OVERWORLD_WEATHER_RAINING || weather == OVERWORLD_WEATHER_HEAVY_RAIN || weather == OVERWORLD_WEATHER_THUNDERSTORM;
    const int wet = rain || (weather >= OVERWORLD_WEATHER_SNOWING && weather <= OVERWORLD_WEATHER_BLIZZARD);
    /* 0305: a rainbow when the rain stops in the daytime outdoors (one in two) */
    if (p3dsBowT > 0) p3dsBowT--;
    else if (p3dsWasRain && !rain && !night && outdoor && p3dsLifeRand(2) == 0) { p3dsBowT = 1800; p3dsBowDouble = p3dsLifeRand(3) == 0; PSPNativeMemLog("[LIFE] a rainbow after the rain%s", p3dsBowDouble ? " (double)" : ""); }
    p3dsWasRain = rain;
    /* 0301 flyer */
    P3DSFly *f = &p3dsFly[0];
    if (f->on) { if (++f->t >= f->life) p3dsFlyKill(0); }
    else if (outdoor && MapHeader_HasWildEncounters(map) && !wet && p3dsLifeRand(1500) == 0) {
        const int sp = p3dsFlyPick(fieldSystem, night, p3dsSeason(p3dsSeasonDay(NULL)));
        const int spr = sp ? P3DS_FollowerSprite(sp, 0, 0) : -1, w = spr >= 0 ? P3DS_WildLoad(5, spr, 0) : 0;
        if (w) { memset(f, 0, sizeof *f); f->on = 1; f->sp = sp; f->w = w; f->dir = p3dsLifeRand(2) ? 3 : 2; f->x0 = x + (f->dir == 3 ? -8 : 8); f->z0 = z - 2 - (int)p3dsLifeRand(4);
            f->life = 300; f->h = 36 + (int)p3dsLifeRand(20); f->kind = (sp == 396 || sp == 397 || sp == 441 || sp == 278 || sp == 163) ? 1 : 0;
            PSPNativeMemLog("[LIFE] species %d flies over (%s)", sp, f->kind ? "bird" : "bug"); }
    }
    /* 0301 a ghost drifting by on haunted nights (Route 209, Lost Tower, Eterna Forest, Old Chateau, Route 210 in the fog) or any foggy night */
    f = &p3dsFly[1];
    if (f->on) { if (++f->t >= f->life) p3dsFlyKill(1); }
    else if ((p3dsSpooky(map) || (outdoor && weather == OVERWORLD_WEATHER_FOG)) && (night || !outdoor) && p3dsLifeRand(2400) == 0) {
        static const u16 kG[] = { 92, 92, 200, 355 }; const int sp = kG[p3dsLifeRand(4)], spr = P3DS_FollowerSprite(sp, 0, 0), w = spr >= 0 ? P3DS_WildLoad(6, spr, 0) : 0;
        if (w) { memset(f, 0, sizeof *f); f->on = 1; f->sp = sp; f->w = w; f->dir = p3dsLifeRand(2) ? 3 : 2; f->x0 = x + (f->dir == 3 ? -6 : 6); f->z0 = z - 1 - (int)p3dsLifeRand(3);
            f->life = 420; f->h = 14; f->kind = 2; PSPNativeMemLog("[LIFE] a ghost (species %d) drifts by", sp); }
    }
    /* 0302 fish rings on water near you (fewer in the rain), eyes in the tall grass at night */
    if (p3dsRipT > 0) p3dsRipT--;
    else if (p3dsLifeRand(rain ? 900 : 360) == 0) { const int tx = x + (int)p3dsLifeRand(13) - 6, tz = z + (int)p3dsLifeRand(9) - 5;
        if (P3DS_WildWaterTile(fieldSystem, tx, tz)) { p3dsRipX = tx; p3dsRipZ = tz; p3dsRipT = 72; } }
    if (p3dsEyeT > 0) { p3dsEyeT--; const int dx = p3dsEyeX - x, dz = p3dsEyeZ - z; if (p3dsEyeT > 10 && dx * dx + dz * dz <= 4) p3dsEyeT = 10; /* they duck */ }
    else if (night && outdoor && p3dsLifeRand(1500) == 0) { const int tx = x + (int)p3dsLifeRand(13) - 6, tz = z + (int)p3dsLifeRand(9) - 5, dx = tx - x, dz = tz - z;
        if (dx * dx + dz * dz >= 9 && P3DS_WildTallTile(fieldSystem, tx, tz) && !p3dsWildAt(-1, tx, tz)) { p3dsEyeX = tx; p3dsEyeZ = tz; p3dsEyeT = 150; PSPNativeMemLog("[LIFE] eyes in the grass at %d,%d", tx, tz); } }
    /* 0303 a shooting star on a clear night outdoors; one in six grants a wish (the next spawn) */
    if (p3dsStarT > 0) p3dsStarT--;
    else if (night && outdoor && weather == OVERWORLD_WEATHER_CLEAR && p3dsLifeRand(3000) == 0) {
        p3dsStarT = 44; p3dsStarX = x + (int)p3dsLifeRand(9) - 4; p3dsStarZ = z - 4; p3dsStarDir = p3dsLifeRand(2) ? 1 : -1;
        if (p3dsLifeRand(6) == 0) { p3dsWishT = 1800; PSPNativeMemLog("[LIFE] a shooting star: a wish"); } else PSPNativeMemLog("[LIFE] a shooting star"); }
    if (p3dsWishT > 1) p3dsWishT--;
    /* 0303 a parade now and then (day, on a route with grass) */
    if (p3dsParadeT > 0) p3dsParadeT--;
    else if (!night && outdoor && MapHeader_HasWildEncounters(map) && p3dsLifeRand(7200) == 0) { int n = 0; for (int i = 0; i < 4; i++) n += p3dsWild[i].on; if (n <= 1) p3dsParadeTry(fieldSystem, pl, x, z); }
}
static void p3dsLifeDraw(FieldSystem *fieldSystem, fx32 py, unsigned anim)
{
    VecFx32 c;
    for (int k = 0; k < 2; k++) { const P3DSFly *f = &p3dsFly[k]; if (!f->on) continue; /* flyers and the ghost: drawn like the wilds, never battled */
        const int edge = f->t < 30 ? f->t : f->life - f->t < 30 ? f->life - f->t : 30;
        int wob = (int)((anim >> 2) & 15); if (wob > 8) wob = 16 - wob;
        c.x = (f->x0 * 16 + 8) * FX32_ONE + (f->dir == 3 ? 1 : -1) * (f->t * (k ? 192 : 16 * 16) / f->life) * FX32_ONE;
        c.z = (f->z0 * 16 + 8) * FX32_ONE + (f->kind == 0 ? (wob - 4) * FX32_ONE : 0);
        c.y = py + (f->h + (f->kind == 1 ? wob / 2 : wob)) * FX32_ONE + (f->w / 2) * FX32_ONE;
        const int alpha = k ? 2 + edge * 14 / 30 : 31;
        p3dsFxAt(&c, k ? 20 : 0, alpha, 1); G3_Translate(0, 3 * FX32_ONE / 16, 0);
        const int sz = f->w, fr = (f->dir == 3 ? 3 : 2) * 2 + ((anim >> 2) & 1);
        G3_TexImageParam(GX_TEXFMT_PLTT16, GX_TEXGEN_NONE, sz == 64 ? GX_TEXSIZE_S64 : GX_TEXSIZE_S32, sz == 64 ? GX_TEXSIZE_T64 : GX_TEXSIZE_T32, GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_TRNS, 0x7FFF8 - (5 + k) * 8);
        G3_TexPlttBase(0x1FF00 + fr * 16, GX_TEXFMT_PLTT16); G3_Color(GX_RGB(31, 31, 31));
        const fx16 hw = (fx16)((sz / 2) * FX16_ONE / 16 * (k ? 10 : 7) / 10);
        G3_Begin(GX_BEGIN_QUADS);
        G3_TexCoord(0, 0); G3_Vtx(-hw, hw, 0); G3_TexCoord(0, sz * FX32_ONE); G3_Vtx(-hw, -hw, 0);
        G3_TexCoord(sz * FX32_ONE, sz * FX32_ONE); G3_Vtx(hw, -hw, 0); G3_TexCoord(sz * FX32_ONE, 0); G3_Vtx(hw, hw, 0);
        G3_End(); G3_PopMtx(1); }
    if (p3dsRipT > 0) { const int age = 72 - p3dsRipT; for (int k = 0; k < 2; k++) { const int a = age - k * 22; if (a < 0) continue; const int al = 12 - a / 5;
        if (al > 0) p3dsGroundRing(fieldSystem, p3dsRipX, p3dsRipZ, py, 2 * FX32_ONE + a * FX32_ONE / 6, al, GX_RGB(24, 30, 31)); } }
    for (int i = 0; i < 4; i++) { const P3DSWild *w = &p3dsWild[i]; if (w->on && w->drinkT > 0 && (w->drinkT % 50) < 30) /* small rings where one drinks */
        p3dsGroundRing(fieldSystem, w->x + p3dsDX(w->dir), w->z + p3dsDZ(w->dir), py, FX32_ONE + ((w->drinkT % 50) * FX32_ONE) / 10, 9, GX_RGB(24, 30, 31)); }
    if (p3dsEyeT > 0) { const int age = 150 - p3dsEyeT;
        if (!(age < 6 || p3dsEyeT < 4 || (age % 48) >= 44)) { const int duck = p3dsEyeT < 10 ? 10 - p3dsEyeT : 0, u = FX16_ONE / 16; const fx16 z = FX16_ONE / 4;
            c.x = (p3dsEyeX * 16 + 8) * FX32_ONE; c.z = (p3dsEyeZ * 16 + 8) * FX32_ONE; c.y = p3dsGroundY(fieldSystem, p3dsEyeX, p3dsEyeZ, py) + (7 - duck / 2) * FX32_ONE;
            p3dsFxAt(&c, 0, 31, 1); G3_Color(GX_RGB(31, 28, 6)); G3_Begin(GX_BEGIN_QUADS);
            for (int e = -1; e <= 1; e += 2) { const int x0 = e * u * 2 - u, h = p3dsEyeT < 10 ? u / 2 : u * 3 / 2; p3dsQuad(x0, 0, x0 + u * 2, h, z); }
            G3_End(); G3_Color(GX_RGB(31, 31, 31)); G3_PopMtx(1); } }
    if (p3dsStarT > 0) { const int age = 44 - p3dsStarT, fadeAll = p3dsStarT < 10 ? p3dsStarT * 3 : age < 6 ? 6 + age * 4 : 31;
        for (int seg = 0; seg < 6; seg++) { const int a = age - seg * 2, al = fadeAll * (6 - seg) / 6; if (a < 0 || al < 1) continue;
            c.x = (p3dsStarX * 16 + 8 + p3dsStarDir * a * 5) * FX32_ONE; c.z = (p3dsStarZ * 16 + 8) * FX32_ONE; c.y = py + (104 - a * 2) * FX32_ONE;
            p3dsFxAt(&c, 6, al, 0); G3_Color(seg == 0 ? GX_RGB(31, 31, 31) : GX_RGB(31, 30, 22));
            { const int r = FX16_ONE / 16 * (seg == 0 ? 2 : 1); G3_Begin(GX_BEGIN_QUADS); p3dsQuad(-r, -r, r, r, 0); G3_End(); }
            G3_PopMtx(1); }
        G3_Color(GX_RGB(31, 31, 31)); }
    if (p3dsBowT > 0 && MapHeader_IsOutdoors(fieldSystem->location->mapHeaderID)) { /* 0305: an arc far to the north */
        static const s32 kC[9] = { 4096, 3784, 2896, 1567, 0, -1567, -2896, -3784, -4096 }, kS[9] = { 0, 1567, 2896, 3784, 4096, 3784, 2896, 1567, 0 };
        static const GXRgb kBand[6] = { GX_RGB(31, 8, 8), GX_RGB(31, 19, 5), GX_RGB(31, 30, 8), GX_RGB(9, 27, 9), GX_RGB(9, 16, 31), GX_RGB(19, 9, 29) };
        const int t = p3dsBowT, left = 1800 - t, alpha = t < 150 ? 1 + t / 19 : left < 150 ? 1 + left / 19 : 9;
        MapObject *pl = PlayerAvatar_GetMapObject(fieldSystem->playerAvatar); VecFx32 pp; MapObject_GetPosPtr(pl, &pp);
        c.x = pp.x; c.z = pp.z - 9 * 16 * FX32_ONE; c.y = py;
        if (P3DS_WeatherFxCfg()) { const VecFx32 v = p3dsCam(&c); p3dsRainbowSoftDraw(&v); return; } /* 0319 */
        p3dsFxAt(&c, 7, alpha, 1);
        for (int b = 0; b < 6; b++) { const s32 ro = 112 - b * 4, ri = ro - 4; G3_Color(kBand[b]); G3_Begin(GX_BEGIN_QUADS);
            for (int g = 0; g < 8; g++) { G3_Vtx((fx16)(ro * kC[g] / 16), (fx16)(ro * kS[g] / 16), 0); G3_Vtx((fx16)(ri * kC[g] / 16), (fx16)(ri * kS[g] / 16), 0);
                G3_Vtx((fx16)(ri * kC[g + 1] / 16), (fx16)(ri * kS[g + 1] / 16), 0); G3_Vtx((fx16)(ro * kC[g + 1] / 16), (fx16)(ro * kS[g + 1] / 16), 0); }
            G3_End(); }
        G3_Color(GX_RGB(31, 31, 31)); G3_PopMtx(1);
    }
}
/* SoulSilver 0313 DexNav, field side (Platinum, 2026-12-14). The search itself (target, chain, odds, dexnav.txt) is the
   platform module p3ds_dexnav.h; this places the searched one in the grass, lets it hear a running player, and starts its
   battle. It uses one of the four visible-wild slots (on top of wild_vis_max) and works with wild_vis off too. */
extern int P3DS_DexNavTarget(void), P3DS_DexNavWant(void), P3DS_DexNavLevelBonus(void), P3DS_DexNavBrilliantRoll(void), P3DS_DexNavShinyRoll(int);
extern void P3DS_DexNavNotHere(int), P3DS_DexNavSpawned(int, int, int, int, int, int), P3DS_DexNavGone(int, const char *), P3DS_DexNavFled(void);
extern void P3DS_DexNavNear(int, int), P3DS_DexNavBattleStart(int), P3DS_DexNavIdle(void);
extern int P3DS_WildPickSpecies(FieldSystem *, int); extern int P3DS_SpeciesEggMove(int, unsigned);
static void P3DS_DexNavField(FieldSystem *fieldSystem, MapObject *pl, int x, int z, int moved)
{
    static int t, lastMap = -1; static unsigned r = 0x1B873593u;
    P3DS_DexNavIdle();
    const int want = P3DS_DexNavWant(); if (!want) { t = 0; return; }
    const int map = fieldSystem->location->mapHeaderID;
    if (map != lastMap) { lastMap = map; t = 45; }
    if (t > 0 && --t > 0) return;
    t = 45; r ^= r << 13; r ^= r >> 17; r ^= r << 5; r ^= (unsigned)svcGetSystemTick();
    const int lv0 = P3DS_WildPickSpecies(fieldSystem, want);
    if (!lv0) { int s, l; if (P3DS_WildPick(fieldSystem, 0, &s, &l)) P3DS_DexNavNotHere(map); return; } /* a grass map without it */
    int i; for (i = 0; i < 4 && p3dsWild[i].on; i++) {} if (i == 4) return;
    for (int tries = 0; tries < 8; tries++) { const unsigned q = r >> (tries * 3);
        const int dx = (int)(q % 13) - 6, dz = (int)((q >> 4) % 11) - 5, d = (dx < 0 ? -dx : dx) + (dz < 0 ? -dz : dz);
        if (d < 4 || d > 7) continue;
        const int tx = x + dx, tz = z + dz; if (!p3dsWildFree(fieldSystem, pl, -1, tx, tz)) continue;
        int lv = lv0 + P3DS_DexNavLevelBonus(); if (lv > 100) lv = 100;
        if (!p3dsWildSpawn(i, want, lv, tx, tz, 0, r)) return;
        P3DSWild *w = &p3dsWild[i]; const int brill = P3DS_DexNavBrilliantRoll();
        { extern int P3DS_Cheat(int); extern void P3DS_HuntChime(void); w->shiny = P3DS_Cheat(2) ? 0 : P3DS_DexNavShinyRoll(brill); if (w->shiny) P3DS_HuntChime(); }
        w->dex = brill ? 2 : 1; w->quirk = 0; w->curious = 0; w->timer = 60; w->ghost = p3dsFloats(want) ? (p3dsIsGhost(want) ? 1 : 2) : 0;
        P3DS_DexNavSpawned(i + 1, want, lv, w->shiny, brill, P3DS_SpeciesEggMove(want, r >> 5));
        PSPNativeMemLog("[WILD] slot %d species %d lv %d is the DexNav search%s%s", i + 1, want, lv, w->shiny ? " SHINY" : "", brill ? " BRILLIANT" : "");
        return; }
    (void)moved;
}
/* the searched one each frame: it rustles in place now and then, shows "!" when you come close, and runs if it hears you
   running within 3 tiles (the chain is lost). 1 = handled (the other movement code is skipped). */
static int P3DS_DexNavMove(FieldSystem *fieldSystem, MapObject *pl, int i, int x, int z, int dist2, int moved)
{
    P3DSWild *w = &p3dsWild[i]; static unsigned k;
    const int dx = w->x - x, dz = w->z - z, dist = (dx < 0 ? -dx : dx) + (dz < 0 ? -dz : dz);
    P3DS_DexNavNear(dist, 0);
    const int loud = moved && PlayerData_HasRunningShoes(PlayerAvatar_PlayerData(fieldSystem->playerAvatar)) == TRUE
        && PlayerAvatar_IsRunButtonHeld(fieldSystem->playerAvatar, gSystem.heldKeys) == TRUE;
    if (loud && dist <= 3 && w->t >= 16) {
        if (!Sound_IsPokemonCryPlaying()) Sound_PlayPokemonCryEx(POKECRY_NORMAL, (u16)w->sp, 0, 100, HEAP_ID_FIELD2, 0);
        PSPNativeMemLog("[WILD] slot %d species %d (DexNav) heard you running and fled", i + 1, w->sp);
        P3DS_DexNavFled(); w->dex = 0; p3dsWildKill(i); return 1; }
    if (loud && dist <= 5 && w->glyphT <= 0) { w->glyph = P3DS_GL_BANG; w->glyphT = 50; w->dir = p3dsDirTo(w->x, w->z, x, z); }
    if (++k % 90 == 0 && w->t >= 16) { w->hop = 6; } /* a rustle in the grass */
    if (w->dex == 2 && w->glyphT <= 0 && (k & 63) == 0) { w->glyph = P3DS_GL_SPARK; w->glyphT = 40; } /* a brilliant one sparkles */
    if (--w->timer <= 0) { w->timer = 70 + (int)(k % 60); w->dir = (int)((k >> 3) & 3); } /* it stays put, looking around */
    (void)dist2;
    return 1;
}
static void P3DS_WildFrame(FieldSystem *fieldSystem)
{
    static int cfg = -1, mx, test, tsp, alive, cries; static int lastMap = -1, lpx, lpz, spawnT, still, lastTod = -1, homeT, homeN; static unsigned rng = 0x9E3779B9u, anim, cfgT;
    if (cfg < 0) { cfg = P3DS_CfgInt("wild_vis", 0) != 0; mx = P3DS_CfgInt("wild_vis_max", 2); if (mx < 0) mx = 0; if (mx > 4) mx = 4; test = P3DS_CfgInt("wild_vis_test", 0) != 0; tsp = P3DS_CfgInt("wild_vis_species", 25);
        rng ^= (unsigned)svcGetSystemTick(); if (!rng) rng = 0x9E3779B9u; p3dsLifeRng ^= rng * 2654435761u; if (!p3dsLifeRng) p3dsLifeRng = 0x2545F491u;
        PSPNativeMemLog("[WILD] wild_vis=%d max=%d test=%d species=%d replace=%d", cfg, mx, test, tsp, P3DS_CfgInt("wild_vis_replace", 0)); }
    if (!cfg && !test && !P3DS_DexNavTarget()) return; /* 0313: the DexNav search works with wild_vis off too */
    if (cfgT++ % 60 == 0) { const int a = P3DS_CfgInt("wild_vis_alive", 0) != 0, c = P3DS_CfgInt("wild_vis_cries", 0) != 0;
        if (a != alive || c != cries) PSPNativeMemLog("[WILD] wild_vis_alive=%d wild_vis_cries=%d", a, c); if (!a && alive) p3dsLifeReset(); alive = a; cries = c; }
    if (!fieldSystem || !fieldSystem->playerAvatar || !fieldSystem->location || !fieldSystem->saveData || !P3DS_FollowerOpen()) return;
    MapObject *pl = PlayerAvatar_GetMapObject(fieldSystem->playerAvatar); if (!pl) return;
    int map = fieldSystem->location->mapHeaderID, x = MapObject_GetX(pl), z = MapObject_GetZ(pl), task = FieldSystem_IsRunningTask(fieldSystem);
    VecFx32 pos; MapObject_GetPosPtr(pl, &pos);
    int hide = PlayerAvatar_GetPlayerState(fieldSystem->playerAvatar) != PLAYER_AVATAR_WALKING || FieldMap_InDistortionWorld(fieldSystem) == TRUE || MapObject_IsHidden(pl);
    int jump = (x - lpx) * (x - lpx) + (z - lpz) * (z - lpz) > 8; const int moved = x != lpx || z != lpz; lpx = x; lpz = z;
    if (map != lastMap) { rng ^= (unsigned)svcGetSystemTick() * 2654435761u; if (!rng) rng = 0x9E3779B9u; } /* 0283: the same walk after a Continue no longer replays the same spawns */
    if (map != lastMap || hide || jump || (task && !test)) { for (int i = 0; i < 4; i++) p3dsWildKill(i); p3dsLifeReset(); lastMap = map; spawnT = 120; still = 0; if (hide || task) return; }
    anim++; rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    still = moved ? 0 : still + 1;
    if (test) { P3DSWild *w = &p3dsWild[0];
        int d = PlayerAvatar_GetFacingDir(fieldSystem->playerAvatar), tx = x + (d == 2 ? -2 : d == 3 ? 2 : 0), tz = z + (d == 0 ? -2 : d == 1 ? 2 : 0);
        if (!w->on) { if (!p3dsWildSpawn(0, tsp, 5, tx, tz, 0, rng)) return; w->ghost = p3dsFloats(tsp) ? (p3dsIsGhost(tsp) ? 1 : 2) : 0; PSPNativeMemLog("[WILD] test sprite species %d at %d,%d", tsp, tx, tz); }
        if (w->t >= 16 && (w->x != tx || w->z != tz)) { w->fx = w->x; w->fz = w->z; w->x = tx; w->z = tz; w->t = 0; }
        if (w->t < 16) w->t++;
        if (w->glyphT > 0) w->glyphT--; else if (alive) { w->glyph = 1 + (int)((anim >> 7) % 7); w->glyphT = 100; } /* test: shows every glyph in turn */
        NNS_G3dGeFlushBuffer(); p3dsWildDraw(w, 1, pos.y, anim); return; }
    NNS_G3dGeFlushBuffer();
    /* alive: the time of day changing sends the ones out now home, one a second (new ones come from the new table) */
    { const int tod = GetTimeOfDay(); if (lastTod >= 0 && tod != lastTod && alive) { homeN = 0; for (int i = 0; i < 4; i++) homeN += p3dsWild[i].on && !p3dsWild[i].dex; homeT = 60;
          if (homeN) PSPNativeMemLog("[WILD] time of day changed (%d -> %d): %d go home", lastTod, tod, homeN); } lastTod = tod; }
    if (homeN > 0 && --homeT <= 0) { homeT = 60; for (int i = 0; i < 4; i++) if (p3dsWild[i].on && !p3dsWild[i].dex) { PSPNativeMemLog("[WILD] slot %d species %d went home", i + 1, p3dsWild[i].sp); p3dsWildKill(i); break; } homeN--; }
    if (alive) p3dsLifeTick(fieldSystem, pl, x, z);
    P3DS_DexNavField(fieldSystem, pl, x, z, moved); /* 0313 DexNav search (dexnav=1) */
    int n = 0; for (int i = 0; i < 4; i++) n += p3dsWild[i].on && !p3dsWild[i].parade && !p3dsWild[i].dex;
    if (spawnT > 0) spawnT--;
    if (cfg && !spawnT && n < mx && homeN <= 0) { spawnT = 90 + (int)(rng >> 25);
        for (int tries = 0; tries < 6; tries++) { int dx = (int)((rng >> (tries * 4)) % 17) - 8, dz = (int)((rng >> (tries * 4 + 2)) % 13) - 6;
            if ((dx < 0 ? -dx : dx) + (dz < 0 ? -dz : dz) < 4) continue;
            int tx = x + dx, tz = z + dz; if (!p3dsWildFree(fieldSystem, pl, -1, tx, tz)) continue;
            int sp, lv; if (!(alive ? p3dsAlivePick(fieldSystem, rng >> 7, &sp, &lv) : P3DS_WildPick(fieldSystem, rng >> 7, &sp, &lv))) break;
            if (!alive && p3dsTownLife(4) && (rng >> 13) % 3 == 0) { const int g = p3dsFestivalGuest(rng >> 3); if (g) { sp = g; PSPNativeMemLog("[WILD] festival guest species %d lv %d", g, lv); } } /* 0311 */
            int show = 0;
            if (alive && sp == 132) { int llv; show = P3DS_WildLeadInfo(fieldSystem, &llv); if (show == 132 || show < 0) show = 0; } /* 0304: Ditto looks like your lead */
            for (int i = 0; i < 4; i++) if (!p3dsWild[i].on) { P3DSWild *w = &p3dsWild[i];
                if (!p3dsWildSpawn(i, sp, lv, tx, tz, show, rng)) break;
                { extern int P3DS_WildShinyRoll(int), P3DS_Cheat(int); extern void P3DS_HuntChime(void), P3DS_Toast(const char *);
                  w->shiny = P3DS_WildShinyRoll(P3DS_Cheat(2)); /* run 119 wild_vis_shiny (default 0 -> always 0) */
                  if (w->shiny && !P3DS_Cheat(2)) { P3DS_HuntChime(); P3DS_Toast("SHINY NEARBY!"); } }
                if (alive) { w->ghost = p3dsFloats(sp) ? (p3dsIsGhost(sp) ? 1 : 2) : 0; w->special = 60 + (int)(rng % 240);
                    if (sp == 143) w->sleep = 1 << 20;
                    if (!w->shiny && !show && p3dsWishT == 0 && ((rng >> 21) % 10) == 0 && sp != 143 && !p3dsIsGhost(sp)) { w->young = 1; w->lv = lv > 5 ? lv - 3 : 2; w->special = 30; } /* 0303: a lost young one */
                    if (sp == P3DS_WildSwarmSpecies(fieldSystem)) spawnT = 25; } /* a swarm comes in groups */
                PSPNativeMemLog("[WILD] slot %d species %d%s pace %s%s%s%s", i + 1, sp, w->shiny ? " SHINY" : "", w->quirk == 1 ? "lazy" : w->quirk == 2 ? "lively" : "calm", w->curious ? " curious" : "",
                    w->young ? " young (lost)" : "", show ? " disguised" : ""); break; }
            break; } }
    for (int i = 0; i < 4; i++) { P3DSWild *w = &p3dsWild[i]; if (!w->on) continue;
        int ddx = w->x - x, ddz = w->z - z; const int dist2 = ddx * ddx + ddz * ddz; if (dist2 > 144) { p3dsWildKill(i); continue; }
        if (w->glyphT > 0) w->glyphT--; if (w->hop > 0) w->hop--;
        if (w->t < 16) w->t++;
        else if ((anim + i) % 8 == 0 && p3dsNpcAt(fieldSystem, pl, w->x, w->z)) { /* 0281: an NPC walked onto it: step aside, or slip away */
            int d0 = (int)((rng >> 5) & 3), k; for (k = 0; k < 4; k++) { const int d = (d0 + k) & 3, nx = w->x + (d == 2 ? -1 : d == 3 ? 1 : 0), nz = w->z + (d == 0 ? -1 : d == 1 ? 1 : 0);
                if ((nx != x || nz != z) && p3dsWildFree(fieldSystem, pl, i, nx, nz)) { p3dsWildStep(w, d); PSPNativeMemLog("[WILD] slot %d species %d steps aside for an NPC", i + 1, w->sp); break; } }
            if (k == 4) { PSPNativeMemLog("[WILD] slot %d species %d slips away (an NPC boxed it in)", i + 1, w->sp); p3dsWildKill(i); continue; } }
        else if (w->dex && P3DS_DexNavMove(fieldSystem, pl, i, x, z, dist2, moved)) { if (!w->on) continue; } /* 0313 the searched one */
        else if (alive && p3dsAliveMove(fieldSystem, pl, i, x, z, dist2, moved, still, anim)) { if (!w->on) continue; }
        else if (alive && w->quirk == 2 && moved && dist2 <= 4 && !(ddx == 0 && ddz == 0)) { /* lively: steps away from a player coming close */
            const int d = p3dsDirTo(x, z, w->x, w->z), nx = w->x + (d == 2 ? -1 : d == 3 ? 1 : 0), nz = w->z + (d == 0 ? -1 : d == 1 ? 1 : 0);
            if (p3dsWildFree(fieldSystem, pl, i, nx, nz)) { p3dsWildStep(w, d); w->timer = 30; } else w->dir = p3dsDirTo(w->x, w->z, x, z); }
        else if (--w->timer <= 0) { w->timer = 40 + (int)((rng >> 3) % 51);
            if (alive) w->timer = w->quirk == 1 ? w->timer * 3 / 2 : w->quirk == 2 ? w->timer * 2 / 3 : w->timer;
            int d = (int)((rng >> 11) & 3);
            const int curiousNow = alive && w->curious && still >= 180 && dist2 <= 36;
            if (curiousNow) d = p3dsDirTo(w->x, w->z, x, z);
            if (curiousNow && dist2 <= 1) w->dir = d; /* already next to the player: faces them */
            else if (alive && !curiousNow && ((rng >> 15) % 3) == 0) w->dir = d; /* looks around */
            else { const int nx = w->x + (d == 2 ? -1 : d == 3 ? 1 : 0), nz = w->z + (d == 0 ? -1 : d == 1 ? 1 : 0);
                if (curiousNow && nx == x && nz == z) w->dir = d; /* curious ones stop next to the player */
                else if (p3dsWildFree(fieldSystem, pl, i, nx, nz) || (nx == x && nz == z && !curiousNow && P3DS_WildGrassTile(fieldSystem, nx, nz))) p3dsWildStep(w, d);
                else w->dir = d; } }
        if (cries && --w->cryT <= 0) { w->cryT = 600 + (int)((rng >> 7) % 900);
            if (dist2 <= 49 && w->t >= 16 && !w->sleep && !Sound_IsPokemonCryPlaying()) { int pan = ddx * 18; if (pan < -100) pan = -100; if (pan > 100) pan = 100;
                int vol = 110 - (int)(dist2 * 9 / 5); if (vol < 35) vol = 35;
                Sound_PlayPokemonCryEx(POKECRY_NORMAL, (u16)w->sp, pan, vol, HEAP_ID_FIELD2, 0); PSPNativeMemLog("[WILD] slot %d species %d calls (pan %d vol %d)", i + 1, w->sp, pan, vol); } }
        if (!task && w->vanish <= 0 && ((w->x == x && w->z == z) || (w->t >= 8 && w->x == x && w->z == z))) {
            PSPNativeMemLog("[WILD] contact slot %d species %d lv %d -> battle", i + 1, w->sp, w->lv);
            int sp = w->sp, lv = w->lv, sh = w->shiny, dex = w->dex;
            if (dex) P3DS_DexNavBattleStart(sp); /* before the kill, so the search keeps this one */
            p3dsWildKill(i);
            /* run 119 wild_vis_shiny: the battle uses the spawn's decision (1 shiny, 2 not: no second roll), then it is cleared */
            { extern int P3DS_CfgInt(const char *, int); extern volatile int P3DS_ShinyForce; if (P3DS_CfgInt("wild_vis_shiny", 0) || dex) P3DS_ShinyForce = sh ? 1 : 2; }
            if (!P3DS_WildBattle(fieldSystem, sp, lv)) { PSPNativeMemLog("[WILD] no battle (repel / cheat_no_encounters)"); if (dex) P3DS_DexNavBattleStart(0); }
            { extern volatile int P3DS_ShinyForce; P3DS_ShinyForce = 0; }
            return; }
        p3dsWildDraw(w, i + 1, pos.y, anim + i * 7); }
    if (alive) p3dsLifeDraw(fieldSystem, pos.y, anim);
}
/* 0311: festivals in the field: a toast the first time a town is entered on a festival day, confetti in the festival's colours
   (hearts on Valentine's) falling around you in towns, and fireworks over summer-festival and New Year nights. The guests come
   from the visible-wild spawns above. town_life 1 or 4; pictures only, nothing saved. Called after P3DS_WildFrame. */
static void P3DS_TownLifeFrame(FieldSystem *fieldSystem)
{
    static const char *const kToast[9] = { "", "HAPPY NEW YEAR!", "HEARTS IN THE AIR TODAY", "GHOSTS OUT TONIGHT...",
        "LIT UP FOR THE HOLIDAYS", "SPRING FLOWER FESTIVAL", "SUMMER FIREWORKS NIGHT", "MOON VIEWING NIGHT", "WINTER SNOW FESTIVAL" }; /* toasts: 23 characters at most */
    static const GXRgb kCol[9][3] = { { 0, 0, 0 },
        { GX_RGB(31, 26, 6), GX_RGB(28, 28, 31), GX_RGB(31, 8, 8) }, { GX_RGB(31, 12, 18), GX_RGB(31, 6, 10), GX_RGB(31, 24, 26) },
        { GX_RGB(31, 16, 2), GX_RGB(20, 6, 26), GX_RGB(10, 26, 8) }, { GX_RGB(31, 5, 5), GX_RGB(6, 24, 8), GX_RGB(31, 31, 31) },
        { GX_RGB(31, 20, 24), GX_RGB(31, 28, 8), GX_RGB(24, 16, 30) }, { GX_RGB(31, 22, 6), GX_RGB(8, 24, 31), GX_RGB(31, 10, 14) },
        { GX_RGB(28, 14, 4), GX_RGB(30, 24, 6), GX_RGB(24, 8, 4) }, { GX_RGB(31, 31, 31), GX_RGB(22, 28, 31), GX_RGB(26, 30, 31) } };
    static const GXRgb kFw[5] = { GX_RGB(31, 8, 8), GX_RGB(31, 26, 6), GX_RGB(10, 24, 31), GX_RGB(12, 31, 12), GX_RGB(28, 12, 31) };
    static const s16 kC[16] = { 4096, 3784, 2896, 1567, 0, -1567, -2896, -3784, -4096, -3784, -2896, -1567, 0, 1567, 2896, 3784 };
    static const s16 kS[16] = { 0, 1567, 2896, 3784, 4096, 3784, 2896, 1567, 0, -1567, -2896, -3784, -4096, -3784, -2896, -1567 };
    enum { N = 8, LIFE = 260, FW = 64 };
    static int ev, checkT, toastEv, lastMap = -1, fwT, fwNext = 240, fwX, fwZ, fwCol; static unsigned frame, r = 0x51ED270Bu; static VecFx32 origin[N];
    if (!fieldSystem || !fieldSystem->location || !fieldSystem->playerAvatar || !fieldSystem->saveData || !P3DS_FollowerOpen()) return;
    MapObject *pl = PlayerAvatar_GetMapObject(fieldSystem->playerAvatar); if (!pl) return;
    const int map = fieldSystem->location->mapHeaderID, entered = map != lastMap;
    if (entered) { lastMap = map; fwT = 0; checkT = 0; frame = 0; }
    if (!p3dsTownLife(4) || !MapHeader_IsOutdoors(map) || FieldMap_InDistortionWorld(fieldSystem) == TRUE || MapObject_IsHidden(pl)) return;
    if (--checkT <= 0) { const int id = p3dsEventToday(); checkT = 900; if (id != ev) { ev = id; frame = 0; PSPNativeMemLog("[EVENT] festival today: %d", id); } }
    if (ev <= 0 || ev >= 9) return;
    const int weather = P3DS_AmbientRenderWeather(fieldSystem, FieldOverworldState_GetWeather(SaveData_GetFieldOverworldState(fieldSystem->saveData)));
    const int rain = weather == OVERWORLD_WEATHER_RAINING || weather == OVERWORLD_WEATHER_HEAVY_RAIN || weather == OVERWORLD_WEATHER_THUNDERSTORM;
    const int snow = weather >= OVERWORLD_WEATHER_SNOWING && weather <= OVERWORLD_WEATHER_BLIZZARD;
    const int tod = GetTimeOfDay(), night = tod == TIMEOFDAY_NIGHT || tod == TIMEOFDAY_LATE_NIGHT, town = p3dsTownMap(map);
    if (entered && town && ev != toastEv) { extern void P3DS_Toast(const char *); toastEv = ev; P3DS_Toast(kToast[ev]); PSPNativeMemLog("[EVENT] festival %d announced on map %d", ev, map); }
    const int x = MapObject_GetX(pl), z = MapObject_GetZ(pl);
    r ^= r << 13; r ^= r >> 17; r ^= r << 5;
    if (fwT > 0) fwT--;
    else if ((ev == P3DS_EV_SUMMER || ev == P3DS_EV_NEWYEAR) && night && !rain && !snow && --fwNext <= 0) {
        fwT = FW; fwX = x + (int)(r % 9) - 4; fwZ = z - 2 - (int)((r >> 8) % 3); fwCol = (int)((r >> 12) % 5); fwNext = 180 + (int)((r >> 16) % 420);
        PSPNativeMemLog("[EVENT] fireworks over map %d", map); }
    const int conf = town && !rain;
    if (!conf && fwT <= 0) return;
    VecFx32 pos; MapObject_GetPosPtr(pl, &pos);
    NNS_G3dGeFlushBuffer();
    if (conf) { /* eight pieces falling slowly around you */
        for (int i = 0; i < N; i++) {
            const unsigned phase = frame + i * (LIFE / N); const int age = (int)(phase % LIFE);
            if (frame == 0 || age == 0) { const unsigned seed = (phase / LIFE + i * 29u + (unsigned)map * 7u) * 2654435761u;
                origin[i] = pos; origin[i].x += ((int)((seed >> 16) % 15) - 7) * 16 * FX32_ONE; origin[i].z += ((int)((seed >> 24) % 11) - 5) * 16 * FX32_ONE; origin[i].y = pos.y + 96 * FX32_ONE; }
            VecFx32 c = origin[i]; int swing = (age + i * 11) % 40; if (swing > 20) swing = 40 - swing;
            c.x += (swing - 10) * FX32_ONE / 2; c.y -= age * 88 * FX32_ONE / LIFE;
            const int edge = age < LIFE / 2 ? age : LIFE - age, fade = edge < 12 ? edge : 12;
            p3dsFxAt(&c, 0, 31, 1);
            if (ev == P3DS_EV_VALENTINE) { if (fade >= 12) p3dsGlyph(P3DS_GL_HEART, 0, frame); }
            else { G3_Color(kCol[ev][(i + (int)(phase / LIFE)) % 3]);
                int w = FX16_ONE * 5 / 64, h = ((frame / 7 + i) & 1) ? FX16_ONE * 5 / 48 : FX16_ONE * 5 / 96; w = w * fade / 12; h = h * fade / 12;
                G3_Begin(GX_BEGIN_QUADS); p3dsQuad(-w, -h, w, h, 0); G3_End(); }
            G3_PopMtx(1); }
        G3_Color(GX_RGB(31, 31, 31)); frame++;
    }
    if (fwT > 0) { /* a burst high over the town: sixteen sparks flying out and drooping, an inner ring of eight, a flash first */
        const int age = FW - fwT, radius = 46 * (2 * age * FW - age * age) / (FW * FW), droop = age * age / (FW * 6), alpha = fwT < 16 ? 1 + fwT * 2 : 31, rr0 = FX16_ONE / 16 * 2;
        for (int ring = 0; ring < 2; ring++) { const int rr = ring ? radius * 6 / 10 : radius;
            for (int k = 0; k < 16; k += ring ? 2 : 1) { VecFx32 c; c.x = (fwX * 16 + 8 + rr * kC[k] / 4096) * FX32_ONE; c.z = (fwZ * 16 + 8) * FX32_ONE; c.y = pos.y + (112 - droop + rr * kS[k] / 4096) * FX32_ONE;
                p3dsFxAt(&c, 6, alpha, 0); G3_Color(ring ? GX_RGB(31, 31, 28) : kFw[fwCol]); G3_Begin(GX_BEGIN_QUADS); p3dsQuad(-rr0, -rr0, rr0, rr0, 0); G3_End(); G3_PopMtx(1); } }
        if (age < 6) { VecFx32 c; c.x = (fwX * 16 + 8) * FX32_ONE; c.z = (fwZ * 16 + 8) * FX32_ONE; c.y = pos.y + 112 * FX32_ONE;
            p3dsFxAt(&c, 6, 31, 0); G3_Color(GX_RGB(31, 31, 31)); G3_Begin(GX_BEGIN_QUADS); p3dsQuad(-rr0 * 3, -rr0 * 3, rr0 * 3, rr0 * 3, 0); G3_End(); G3_PopMtx(1); }
        G3_Color(GX_RGB(31, 31, 31));
    }
}
