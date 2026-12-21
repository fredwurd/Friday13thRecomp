/*
 * f13_cheats.c - session-only cheat menu for Friday the 13th Recomp.
 *
 * The host adds a "Cheats" section to recomp-ui's in-game menu. Pokes only
 * run in active play (mode 1 or 2) with the same health and counter limits as
 * the achievement watcher, so they never touch the title/setup map, game-over
 * or ending screens. Cheats are not persisted. The first row is a read-only
 * marker that names what made Recomp Achievements unlocks Casual this session:
 * cheats, a save-state load or rewind.
 *
 * Addresses are in f13_ram.h; see local/ref/RAM-MAP.md for the full map.
 */
#include "f13_cheats.h"

#include "cyc_mod.h"
#include "f13_achievements.h"
#include "f13_ram.h"

#include <string.h>

#define F13_MAX_HEALTH 32u
#define F13_MAX_VITAMINS 9u
#define F13_PROGRESS_KEY 0x80u
#define F13_PROGRESS_FLASHLIGHT 0x01u

static bool g_infinite_health;
static F13CheatWeapon g_weapon = F13_CHEAT_WEAPON_NORMAL;
static bool g_cheat_marked;

static void mark_cheat_used(void)
{
    if (g_cheat_marked) return;
    g_cheat_marked = true;
    f13_ach_cheat_used();
}

static bool peek_byte(uint16_t address, uint8_t *value)
{
    return cyc_mod_peek_ok(address, value);
}

/* Returns true when the byte was below target and the poke succeeded. */
static bool poke_if_below(uint16_t address, uint8_t target)
{
    uint8_t value;
    if (!peek_byte(address, &value) || value >= target) return false;
    return cyc_mod_poke(address, target);
}

static bool set_bits_if_missing(uint16_t address, uint8_t bits)
{
    uint8_t value;
    if (!peek_byte(address, &value) || (value & bits) == bits) return false;
    return cyc_mod_poke(address, (uint8_t)(value | bits));
}

bool f13_cheats_in_play(void)
{
    uint8_t mode, hp, children, other, weapon, counselor, day;

    /* Mode 0 is the title/setup map. Modes 1 and 2 are outdoor play and
     * building play/message. */
    if (!peek_byte(F13_RAM_MODE, &mode) || (mode != 1 && mode != 2))
        return false;
    if (!peek_byte(F13_RAM_HEALTH, &hp) ||
        !peek_byte(F13_RAM_CHILDREN, &children) ||
        !peek_byte(F13_RAM_OTHER_COUNSELORS, &other) ||
        !peek_byte(F13_RAM_WEAPON, &weapon) ||
        !peek_byte(F13_RAM_COUNSELOR, &counselor) ||
        !peek_byte(F13_RAM_DAY, &day))
        return false;

    return hp >= 1 &&
           f13_ram_fields_ok(hp, other, children, day, counselor, weapon);
}

static void apply_infinite_health(void)
{
    uint8_t health;
    unsigned i;

    if (!g_infinite_health || !f13_cheats_in_play()) return;

    if (peek_byte(F13_RAM_HEALTH, &health) && health < F13_MAX_HEALTH &&
        cyc_mod_poke(F13_RAM_HEALTH, F13_MAX_HEALTH))
        cyc_mod_poke(F13_RAM_HEALTH_BAR_REFRESH, 1);

    /* Keep the stored copy full too, so alarm damage and counselor switches
     * cannot bring the active counselor below full health. Skip counselors
     * whose unavailable bit is set. */
    for (i = 0; i < 6; i++) {
        uint8_t alive;
        if (!peek_byte((uint16_t)(F13_RAM_ALIVE_FLAGS + i), &alive) ||
            (alive & 0x80u))
            continue;
        poke_if_below((uint16_t)(F13_RAM_STORED_HEALTH + i), F13_MAX_HEALTH);
    }
}

static void apply_weapon(void)
{
    uint8_t current;

    if (g_weapon == F13_CHEAT_WEAPON_NORMAL || !f13_cheats_in_play()) return;
    if (!peek_byte(F13_RAM_WEAPON, &current)) return;

    uint8_t wanted = (uint8_t)((int)g_weapon - 1);
    if (current == wanted) return;
    if (cyc_mod_poke(F13_RAM_WEAPON, wanted))
        cyc_mod_poke(F13_RAM_WEAPON_ICON_REFRESH, 1);
}

void f13_cheats_power_on(void)
{
    g_infinite_health = false;
    g_weapon = F13_CHEAT_WEAPON_NORMAL;
    g_cheat_marked = false;
}

static void apply_enabled(void)
{
    if (cyc_mod_isolated()) return;
    if (!g_infinite_health && g_weapon == F13_CHEAT_WEAPON_NORMAL) return;
    if (!f13_cheats_in_play()) return;

    if (g_infinite_health) apply_infinite_health();
    if (g_weapon != F13_CHEAT_WEAPON_NORMAL) apply_weapon();
}

void f13_cheats_frame(void)
{
    apply_enabled();
}

void f13_cheats_frame_end(void)
{
    apply_enabled();
}

bool f13_cheats_infinite_health(void)
{
    return g_infinite_health;
}

void f13_cheats_set_infinite_health(bool enabled)
{
    if (enabled && !g_infinite_health) mark_cheat_used();
    g_infinite_health = enabled;
    if (enabled) apply_infinite_health();
}

F13CheatWeapon f13_cheats_weapon(void)
{
    return g_weapon;
}

bool f13_cheats_set_weapon(F13CheatWeapon weapon)
{
    if ((int)weapon < (int)F13_CHEAT_WEAPON_NORMAL ||
        (int)weapon >= (int)F13_CHEAT_WEAPON_COUNT)
        return false;
    if (weapon != F13_CHEAT_WEAPON_NORMAL) mark_cheat_used();
    g_weapon = weapon;
    if (weapon != F13_CHEAT_WEAPON_NORMAL) apply_weapon();
    return true;
}

bool f13_cheats_give_items(void)
{
    bool changed = false;

    if (!f13_cheats_in_play()) return false;

    if (poke_if_below(F13_RAM_LIGHTER, 1)) changed = true;
    if (poke_if_below(F13_RAM_FLASHLIGHT, 1)) changed = true;
    if (poke_if_below(F13_RAM_VITAMINS, F13_MAX_VITAMINS)) changed = true;
    if (poke_if_below(F13_RAM_KEY, 1)) changed = true;
    if (poke_if_below(F13_RAM_SWEATER, 1)) changed = true;

    /* The normal pickup routine sets these two bits along with the items.
     * Keep the other progress bits intact. */
    if (set_bits_if_missing(F13_RAM_PROGRESS_A, F13_PROGRESS_KEY)) changed = true;
    if (set_bits_if_missing(F13_RAM_PROGRESS_B, F13_PROGRESS_FLASHLIGHT)) changed = true;

    if (changed) {
        /* Refreshes the vitamin count HUD. The four item icons redraw only
         * when the game next runs $89C2: pickup, CURE/CHANGE action, or
         * building entry. */
        cyc_mod_poke(F13_RAM_ITEM_REFRESH, 1);
        mark_cheat_used();
    }
    return true;
}

void f13_cheats_reset(void)
{
    g_infinite_health = false;
    g_weapon = F13_CHEAT_WEAPON_NORMAL;
}

#ifdef CYC_WITH_RECOMP_UI
#define F13_CHEAT_KEY_INFINITE_HEALTH "f13.cheats.infinite_health"
#define F13_CHEAT_KEY_WEAPON "f13.cheats.weapon"
#define F13_CHEAT_KEY_GIVE_ITEMS "f13.cheats.give_items"
#define F13_CHEAT_KEY_RESET "f13.cheats.reset"
#define F13_CHEAT_KEY_CASUAL "f13.cheats.casual"

static const char *const s_weapon_choices[] = {
    "Normal", "Torch", "Knife", "Axe", "Rock", "Machete", "Pitchfork"
};

/* One entry per F13AchCasual bitmask value: cheats 1, save state 2, rewind 4. */
static const char *const s_casual_choices[] = {
    "Ranked",
    "Casual: cheats",
    "Casual: save state",
    "Casual: cheats, save state",
    "Casual: rewind",
    "Casual: cheats, rewind",
    "Casual: save state, rewind",
    "Casual: cheats, save state, rewind"
};

const RecompRuntimeUiItem f13_cheat_menu_items[F13_CHEAT_MENU_ITEM_COUNT] = {
    {
        F13_CHEAT_KEY_CASUAL, "Cheats", "Unlocks",
        "Ranked unlocks count on leaderboards. Cheats, save states or rewind "
        "make unlocks Casual for this session.",
        RECOMP_RUNTIME_UI_CHOICE, 0, 7, 1, s_casual_choices,
        sizeof(s_casual_choices) / sizeof(s_casual_choices[0]), NULL
    },
    {
        F13_CHEAT_KEY_INFINITE_HEALTH, "Cheats", "Infinite health",
        "Keep every living counselor at 32 health during play. Makes Recomp "
        "Achievements Casual for this session.",
        RECOMP_RUNTIME_UI_BOOL, 0, 1, 1, NULL, 0, NULL
    },
    {
        F13_CHEAT_KEY_WEAPON, "Cheats", "Weapon",
        "Force a weapon during play. Normal stops forcing one. Makes Recomp "
        "Achievements Casual for this session.",
        RECOMP_RUNTIME_UI_CHOICE, 0, 6, 1, s_weapon_choices,
        sizeof(s_weapon_choices) / sizeof(s_weapon_choices[0]), NULL
    },
    {
        F13_CHEAT_KEY_GIVE_ITEMS, "Cheats", "Give all items",
        "Give the active counselor the lighter, flashlight, nine vitamins, key "
        "and sweater. Icons refresh after the next pickup, CURE/CHANGE "
        "action, or building entry. Makes Recomp Achievements Casual for this "
        "session.",
        RECOMP_RUNTIME_UI_ACTION, 0, 0, 0, NULL, 0, NULL
    },
    {
        F13_CHEAT_KEY_RESET, "Cheats", "Reset cheats",
        "Turn off infinite health and the weapon override. Items already given "
        "stay.",
        RECOMP_RUNTIME_UI_ACTION, 0, 0, 0, NULL, 0, NULL
    },
};

const size_t f13_cheat_menu_item_count =
    sizeof(f13_cheat_menu_items) / sizeof(f13_cheat_menu_items[0]);

static bool key_is(const RecompRuntimeUiItem *item, const char *key)
{
    return item && item->key && strcmp(item->key, key) == 0;
}

static int cheat_get_value(void *context, const RecompRuntimeUiItem *item,
                           int *value_out)
{
    (void)context;
    if (!item || !value_out) return 0;
    if (key_is(item, F13_CHEAT_KEY_CASUAL)) {
        *value_out = (int)f13_ach_casual_reasons();
        return 1;
    }
    if (key_is(item, F13_CHEAT_KEY_INFINITE_HEALTH)) {
        *value_out = f13_cheats_infinite_health() ? 1 : 0;
        return 1;
    }
    if (key_is(item, F13_CHEAT_KEY_WEAPON)) {
        *value_out = (int)f13_cheats_weapon();
        return 1;
    }
    return 0;
}

static int cheat_set_value(void *context, const RecompRuntimeUiItem *item,
                           int value)
{
    (void)context;
    if (!item) return 0;
    if (key_is(item, F13_CHEAT_KEY_INFINITE_HEALTH)) {
        f13_cheats_set_infinite_health(value != 0);
        return 1;
    }
    if (key_is(item, F13_CHEAT_KEY_WEAPON))
        return f13_cheats_set_weapon((F13CheatWeapon)value) ? 1 : 0;
    return 0;
}

static int cheat_run_action(void *context, const RecompRuntimeUiItem *item)
{
    (void)context;
    if (!item) return 0;
    if (key_is(item, F13_CHEAT_KEY_GIVE_ITEMS))
        return f13_cheats_give_items() ? 1 : 0;
    if (key_is(item, F13_CHEAT_KEY_RESET)) {
        f13_cheats_reset();
        return 1;
    }
    return 0;
}

static int cheat_is_enabled(void *context, const RecompRuntimeUiItem *item)
{
    (void)context;
    /* The Unlocks row is a read-only session marker. */
    if (key_is(item, F13_CHEAT_KEY_CASUAL)) return 0;
    if (key_is(item, F13_CHEAT_KEY_GIVE_ITEMS)) return f13_cheats_in_play() ? 1 : 0;
    return 1;
}

const RecompRuntimeUiCallbacks f13_cheat_menu_callbacks = {
    .context = NULL,
    .get_value = cheat_get_value,
    .set_value = cheat_set_value,
    .run_action = cheat_run_action,
    .is_enabled = cheat_is_enabled,
    .save = NULL,
    .visibility_changed = NULL,
    .get_text = NULL,
    .set_text = NULL,
};
#endif
