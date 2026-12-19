/*
 * f13_achievements.c - Recomp Achievements support for Friday the 13th Recomp.
 *
 * Recomp Achievements has no NES memory-list console yet, so this is an events
 * list: the host watches the game's RAM and fires stable event names. The SDK
 * talks only to RecompLauncher over its local pipe and does nothing when the
 * game starts another way.
 *
 * Addresses are from the Friday the 13th (USA) RAM map:
 *   $0038 mode (0 = title/setup map, 1 = outdoor play, 2 = building play/message),
 *   $0503 children left, $0504 other counselors left, $0505 active health,
 *   $0506 weapon, $0507 active counselor,
 *   $0516 zombie kills, $0517-$051B items, $051C Jason health,
 *   $0521 fireplaces lit, $0522 day (0-2; 3 = after the win),
 *   $051D/$051E woods/cave entries.
 * The $0500-$0522 window and the mode byte $0038 are read each frame.
 */
#include "f13_achievements.h"

#include "cyc_mod.h"
#include "rl_achievements.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifndef CYC_BUILD_VERSION
#define CYC_BUILD_VERSION "development"
#endif

#define F13_RAM_MODE 0x0038u
#define F13_RAM_BASE 0x0500u
#define F13_RAM_LENGTH 0x23u

/* Offsets within the $0500-$0522 window. */
#define F13_RAM_CHILDREN 0x03u         /* $0503 */
#define F13_RAM_OTHER_COUNSELORS 0x04u /* $0504 */
#define F13_RAM_HEALTH 0x05u           /* $0505 */
#define F13_RAM_WEAPON 0x06u           /* $0506 */
#define F13_RAM_COUNSELOR 0x07u        /* $0507 */
#define F13_RAM_ZOMBIE_KILLS 0x16u     /* $0516 */
#define F13_RAM_LIGHTER 0x17u          /* $0517 */
#define F13_RAM_FLASHLIGHT 0x18u       /* $0518 */
#define F13_RAM_VITAMINS 0x19u         /* $0519 */
#define F13_RAM_KEY 0x1Au              /* $051A */
#define F13_RAM_SWEATER 0x1Bu          /* $051B */
#define F13_RAM_JASON_HP 0x1Cu         /* $051C */
#define F13_RAM_WOODS_ENTRIES 0x1Du    /* $051D */
#define F13_RAM_CAVE_ENTRIES 0x1Eu     /* $051E */
#define F13_RAM_FIREPLACES 0x21u       /* $0521 */
#define F13_RAM_DAY 0x22u              /* $0522 */

enum {
    CORE_LIGHTER = 1u << 0,
    CORE_FLASHLIGHT = 1u << 1,
    CORE_KEY = 1u << 2,
    CORE_VITAMINS = 1u << 3,
    CORE_SWEATER = 1u << 4,
    CORE_ALL = CORE_LIGHTER | CORE_FLASHLIGHT | CORE_KEY | CORE_VITAMINS | CORE_SWEATER
};

#define WEAPON_ALL 0x3Fu

typedef struct {
    uint8_t hp, day, other, children, counselor, weapon;
    uint8_t lighter, flashlight, vitamins, key, sweater;
    uint8_t fires, woods, caves, kills, jason_hp;
    uint8_t mode;
} Snapshot;

typedef struct {
    bool in_run;
    bool first_fire, all_fires;
    bool woods, caves, both_paths;
    bool sixty_kills;
    bool torch, axe;
    bool all_weapons;
    bool core_items;
    bool night_done;
    uint8_t weapons;
    uint8_t core;
} RunState;

static Snapshot g_prev;
static RunState g_run;
static bool g_have_prev;
static bool g_pending_start;
static bool g_sdk_ready;

static void ensure_sdk(void)
{
    if (g_sdk_ready) return;
    g_sdk_ready = true;
    rl_ach_set_info("friday13threcomp", CYC_BUILD_VERSION);
    rl_ach_init("", NULL, NULL);
    atexit(rl_ach_shutdown);
}

static void read_ram(uint8_t *ram)
{
    unsigned i;
    for (i = 0; i < F13_RAM_LENGTH; i++)
        ram[i] = cyc_mod_peek((uint16_t)(F13_RAM_BASE + i));
}

static void read_snapshot(Snapshot *s, const uint8_t *ram)
{
    s->hp = ram[F13_RAM_HEALTH];
    s->day = ram[F13_RAM_DAY];
    s->other = ram[F13_RAM_OTHER_COUNSELORS];
    s->children = ram[F13_RAM_CHILDREN];
    s->counselor = ram[F13_RAM_COUNSELOR];
    s->weapon = ram[F13_RAM_WEAPON];
    s->lighter = ram[F13_RAM_LIGHTER];
    s->flashlight = ram[F13_RAM_FLASHLIGHT];
    s->vitamins = ram[F13_RAM_VITAMINS];
    s->key = ram[F13_RAM_KEY];
    s->sweater = ram[F13_RAM_SWEATER];
    s->fires = ram[F13_RAM_FIREPLACES];
    s->woods = ram[F13_RAM_WOODS_ENTRIES];
    s->caves = ram[F13_RAM_CAVE_ENTRIES];
    s->kills = ram[F13_RAM_ZOMBIE_KILLS];
    s->jason_hp = ram[F13_RAM_JASON_HP];
    s->mode = cyc_mod_peek(F13_RAM_MODE);
}

static bool plausible_fields(const Snapshot *s)
{
    return s->hp <= 32 &&
           s->other <= 5 &&
           s->children >= 1 && s->children <= 15 &&
           s->day <= 2 &&
           s->counselor <= 5 &&
           s->weapon <= 5;
}

static bool plausible_run(const Snapshot *s)
{
    return s->hp >= 1 && plausible_fields(s);
}

static uint8_t core_from_snapshot(const Snapshot *s)
{
    uint8_t core = 0;
    if (s->lighter > 0) core |= CORE_LIGHTER;
    if (s->flashlight > 0) core |= CORE_FLASHLIGHT;
    if (s->key > 0) core |= CORE_KEY;
    if (s->vitamins > 0) core |= CORE_VITAMINS;
    if (s->sweater > 0) core |= CORE_SWEATER;
    return core;
}

static bool run_progressed(const Snapshot *s)
{
    return s->day > 0 || s->other < 5 || s->children < 15 ||
           s->kills > 0 || s->fires > 0 || s->woods > 0 || s->caves > 0 ||
           s->weapon != 3 || core_from_snapshot(s) != 0;
}

static void start_run(const Snapshot *s)
{
    memset(&g_run, 0, sizeof g_run);
    g_run.in_run = true;
    g_run.night_done = (s->jason_hp == 0);
    g_pending_start = false;
    g_run.core = core_from_snapshot(s);
    if (g_run.core == CORE_ALL) g_run.core_items = true;
    if (s->fires >= 1) g_run.first_fire = true;
    if (s->fires >= 7) g_run.all_fires = true;
    if (s->woods >= 3) g_run.woods = true;
    if (s->caves >= 3) g_run.caves = true;
    if (g_run.woods && g_run.caves) g_run.both_paths = true;
    if (s->kills >= 60) g_run.sixty_kills = true;
    if (s->weapon <= 5) g_run.weapons = (uint8_t)(1u << s->weapon);
    if (s->weapon == 0) g_run.torch = true;
    if (s->weapon == 2) g_run.axe = true;
    if (g_run.weapons == WEAPON_ALL) g_run.all_weapons = true;
}

static void baseline(const uint8_t *ram)
{
    Snapshot s;
    read_snapshot(&s, ram);
    memset(&g_run, 0, sizeof g_run);
    g_pending_start = false;
    if (plausible_run(&s) ||
        (s.hp == 0 && plausible_fields(&s) && run_progressed(&s)))
        start_run(&s);
    g_prev = s;
    g_have_prev = true;
}

static void track(const uint8_t *ram)
{
    Snapshot s;
    read_snapshot(&s, ram);

    if (!g_have_prev) {
        g_prev = s;
        g_have_prev = true;
        return;
    }

    if (!g_run.in_run) {
        /* A new game opens on the camp map ($0038 = 0), shows the intro
         * message ($0038 = 2), then starts active play ($0038 = 1). Hold
         * arrive_at_camp until the player actually takes control. */
        if (s.hp == 0 || !plausible_fields(&s)) {
            g_pending_start = false;
        } else if (g_pending_start) {
            if (s.mode == 1 && plausible_run(&s)) {
                start_run(&s);
                rl_ach_event("arrive_at_camp");
            }
        } else if (g_prev.hp == 0 && s.hp > 0 && plausible_run(&s)) {
            g_pending_start = true;
            if (s.mode == 1) {
                start_run(&s);
                rl_ach_event("arrive_at_camp");
            }
        }
        g_prev = s;
        return;
    }

    /* Game over: no counselors left or all children are gone. */
    if (s.other == 0xFF || s.children == 0) {
        memset(&g_run, 0, sizeof g_run);
        g_pending_start = false;
        g_prev = s;
        return;
    }

    /* Day 3 exists only on the frame after Start on the ending text. A run
     * loaded there is already past the fight, so close it without events. */
    if (s.day == 3 && g_prev.day < 3) {
        memset(&g_run, 0, sizeof g_run);
        g_pending_start = false;
        g_prev = s;
        return;
    }

    /* Jason's health ($051C) reaches 0 when he is defeated and the ROM starts
     * the day-end sequence. That is the night's finish, before the ending text
     * waits for Start. */
    if (s.jason_hp == 0 && g_prev.jason_hp > 0 && !g_run.night_done) {
        g_run.night_done = true;
        if (s.day == 0) {
            rl_ach_event("clear_day_1");
        } else if (s.day == 1) {
            rl_ach_event("clear_day_2");
        } else if (s.day == 2) {
            rl_ach_event("beat_game");
            if (s.other == 5) rl_ach_event("win_all_counselors_alive");
            if (s.other == 0) rl_ach_event("win_lone_survivor");
            memset(&g_run, 0, sizeof g_run);
            g_pending_start = false;
            g_prev = s;
            return;
        }
    }

    if (s.day == 1 && g_prev.day == 0) g_run.night_done = false;
    else if (s.day == 2 && g_prev.day == 1) g_run.night_done = false;

    /* Per-counselor counters are swapped when the active counselor changes.
     * Only an increase with the same counselor is a pickup or an entry. */
    bool same_counselor = s.counselor == g_prev.counselor;

    if (same_counselor && s.lighter > g_prev.lighter && !(g_run.core & CORE_LIGHTER)) {
        g_run.core |= CORE_LIGHTER;
        rl_ach_event("pickup_lighter");
    }
    if (same_counselor && s.flashlight > g_prev.flashlight && !(g_run.core & CORE_FLASHLIGHT)) {
        g_run.core |= CORE_FLASHLIGHT;
        rl_ach_event("pickup_flashlight");
    }
    if (same_counselor && s.key > g_prev.key && !(g_run.core & CORE_KEY)) {
        g_run.core |= CORE_KEY;
        rl_ach_event("pickup_key");
    }
    if (same_counselor && s.vitamins > g_prev.vitamins) g_run.core |= CORE_VITAMINS;
    if (same_counselor && s.sweater > g_prev.sweater && !(g_run.core & CORE_SWEATER)) {
        g_run.core |= CORE_SWEATER;
        rl_ach_event("get_sweater");
    }
    if (g_run.core == CORE_ALL && !g_run.core_items) {
        g_run.core_items = true;
        rl_ach_event("collect_core_items");
    }

    if (same_counselor && s.fires > g_prev.fires) {
        if (s.fires >= 1 && !g_run.first_fire) {
            g_run.first_fire = true;
            rl_ach_event("light_first_fireplace");
        }
        if (s.fires >= 7 && !g_run.all_fires) {
            g_run.all_fires = true;
            rl_ach_event("light_all_fireplaces");
        }
    }

    if (same_counselor && s.woods > g_prev.woods && s.woods >= 3 && !g_run.woods) {
        g_run.woods = true;
        rl_ach_event("enter_woods");
    }
    if (same_counselor && s.caves > g_prev.caves && s.caves >= 3 && !g_run.caves) {
        g_run.caves = true;
        rl_ach_event("enter_caves");
    }
    if (g_run.woods && g_run.caves && !g_run.both_paths) {
        g_run.both_paths = true;
        rl_ach_event("explore_woods_and_caves");
    }

    if (same_counselor && s.kills > g_prev.kills && s.kills >= 60 && !g_run.sixty_kills) {
        g_run.sixty_kills = true;
        rl_ach_event("kill_60_zombies");
    }

    if (same_counselor) {
        if (s.weapon <= 5) g_run.weapons |= (uint8_t)(1u << s.weapon);
        if (s.weapon == 0 && !g_run.torch) {
            g_run.torch = true;
            rl_ach_event("get_torch");
        }
        if (s.weapon == 2 && !g_run.axe) {
            g_run.axe = true;
            rl_ach_event("get_axe");
        }
        if (g_run.weapons == WEAPON_ALL && !g_run.all_weapons) {
            g_run.all_weapons = true;
            rl_ach_event("hold_all_weapons");
        }
    }

    g_prev = s;
}

void f13_ach_power_on(void)
{
    ensure_sdk();
    memset(&g_prev, 0, sizeof g_prev);
    memset(&g_run, 0, sizeof g_run);
    g_have_prev = false;
    g_pending_start = false;
}

void f13_ach_frame(void)
{
    uint8_t ram[F13_RAM_LENGTH];

    ensure_sdk();
    if (cyc_mod_isolated()) return;
    rl_ach_frame();
    read_ram(ram);
    track(ram);
}

void f13_ach_state_loaded(void)
{
    uint8_t ram[F13_RAM_LENGTH];

    ensure_sdk();
    rl_ach_save_loaded();
    rl_ach_casual("save_state");
    read_ram(ram);
    baseline(ram);
}
