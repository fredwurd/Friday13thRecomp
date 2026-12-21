/*
 * f13_cheats.h - session-only cheat menu for Friday the 13th Recomp.
 *
 * Cheats are applied by the host while a game is in progress. They are not
 * stored in config.ini or save states, and reset when the machine powers on
 * or when Reset cheats is used. Enabling a cheat marks the session Casual for
 * Recomp Achievements. The Cheats page also has a read-only Unlocks marker
 * that shows whether cheats, a save state or rewind made the session Casual.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#ifdef CYC_WITH_RECOMP_UI
#include "recomp_runtime_ui.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef enum F13CheatWeapon {
    F13_CHEAT_WEAPON_NORMAL = 0,
    F13_CHEAT_WEAPON_TORCH = 1,
    F13_CHEAT_WEAPON_KNIFE = 2,
    F13_CHEAT_WEAPON_AXE = 3,
    F13_CHEAT_WEAPON_ROCK = 4,
    F13_CHEAT_WEAPON_MACHETE = 5,
    F13_CHEAT_WEAPON_PITCHFORK = 6,
    F13_CHEAT_WEAPON_COUNT = 7
} F13CheatWeapon;

/* Reset cheat state on power-on (not on save-state load). */
void f13_cheats_power_on(void);

/* True in outdoor or building/message play (mode 1 or 2) while the run has
 * plausible health and counters. False on the title/setup map, game over and
 * after the win. */
bool f13_cheats_in_play(void);

/* Apply the enabled cheats before the game runs and after its frame ends. */
void f13_cheats_frame(void);
void f13_cheats_frame_end(void);

bool f13_cheats_infinite_health(void);
void f13_cheats_set_infinite_health(bool enabled);

F13CheatWeapon f13_cheats_weapon(void);
/* Returns false for a value outside F13CheatWeapon. */
bool f13_cheats_set_weapon(F13CheatWeapon weapon);

/* Give the active counselor the lighter, flashlight, 9 vitamins, key and
 * sweater. Returns false outside active play (title, game over, ending). */
bool f13_cheats_give_items(void);

/* Turn off infinite health and the weapon override. */
void f13_cheats_reset(void);

#ifdef CYC_WITH_RECOMP_UI
#define F13_CHEAT_MENU_ITEM_COUNT 5
extern const RecompRuntimeUiItem f13_cheat_menu_items[F13_CHEAT_MENU_ITEM_COUNT];
extern const size_t f13_cheat_menu_item_count;
extern const RecompRuntimeUiCallbacks f13_cheat_menu_callbacks;
#endif

#ifdef __cplusplus
}
#endif
