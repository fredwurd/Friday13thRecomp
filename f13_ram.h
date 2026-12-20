/*
 * f13_ram.h - Friday the 13th (USA) RAM addresses shared by host modules.
 *
 * Used by the achievement watcher (f13_achievements.c) and the cheat menu
 * (f13_cheats.c). See local/ref/RAM-MAP.md for the full map.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define F13_RAM_MODE 0x0038u
#define F13_RAM_BASE 0x0500u
#define F13_RAM_LENGTH 0x23u

#define F13_RAM_CHILDREN 0x0503u
#define F13_RAM_OTHER_COUNSELORS 0x0504u
#define F13_RAM_HEALTH 0x0505u
#define F13_RAM_WEAPON 0x0506u
#define F13_RAM_COUNSELOR 0x0507u
#define F13_RAM_ZOMBIE_KILLS 0x0516u
#define F13_RAM_LIGHTER 0x0517u
#define F13_RAM_FLASHLIGHT 0x0518u
#define F13_RAM_VITAMINS 0x0519u
#define F13_RAM_KEY 0x051Au
#define F13_RAM_SWEATER 0x051Bu
#define F13_RAM_JASON_HP 0x051Cu
#define F13_RAM_WOODS_ENTRIES 0x051Du
#define F13_RAM_CAVE_ENTRIES 0x051Eu
#define F13_RAM_PROGRESS_A 0x051Fu
#define F13_RAM_PROGRESS_B 0x0520u
#define F13_RAM_FIREPLACES 0x0521u
#define F13_RAM_DAY 0x0522u
#define F13_RAM_HEALTH_BAR_REFRESH 0x0578u
#define F13_RAM_WEAPON_ICON_REFRESH 0x057Bu
#define F13_RAM_ITEM_REFRESH 0x05BAu
#define F13_RAM_STORED_HEALTH 0x0738u
#define F13_RAM_ALIVE_FLAGS 0x0748u

/* Offset of an address in the $0500-$0522 window the watcher reads each frame. */
#define F13_RAM_WINDOW_OFFSET(addr) ((unsigned)((addr) - F13_RAM_BASE))

/* Sanity limits for an in-progress run. Health 0 is allowed here for a
 * mid-death state; callers that need a live counselor check hp >= 1. */
static inline bool f13_ram_fields_ok(uint8_t hp, uint8_t other_counselors,
                                     uint8_t children, uint8_t day,
                                     uint8_t counselor, uint8_t weapon)
{
    return hp <= 32 &&
           other_counselors <= 5 &&
           children >= 1 && children <= 15 &&
           day <= 2 &&
           counselor <= 5 &&
           weapon <= 5;
}
