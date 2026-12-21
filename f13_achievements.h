/*
 * f13_achievements.h - Recomp Achievements events for Friday the 13th Recomp.
 *
 * The host reads the game's RAM and sends named events to RecompLauncher.
 * Outside RecompLauncher the SDK calls do nothing.
 */
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* What made Recomp Achievements unlocks Casual during this session. */
typedef enum F13AchCasual {
    F13_ACH_CASUAL_NONE = 0,
    F13_ACH_CASUAL_CHEATS = 1u << 0,
    F13_ACH_CASUAL_SAVE_STATE = 1u << 1,
    F13_ACH_CASUAL_REWIND = 1u << 2,
    F13_ACH_CASUAL_ALL = F13_ACH_CASUAL_CHEATS | F13_ACH_CASUAL_SAVE_STATE |
                         F13_ACH_CASUAL_REWIND
} F13AchCasual;

void f13_ach_power_on(void);
void f13_ach_frame(void);
void f13_ach_state_loaded(void);
/* A rewind restored an earlier moment. Same as a save-state load, with reason
 * rewind. */
void f13_ach_rewind_loaded(void);

/* Mark the rest of the session Casual because a cheat was enabled or applied. */
void f13_ach_cheat_used(void);

/* F13AchCasual bitmask of cheats, save states and rewind that made unlocks
 * Casual in this session. Cleared on power on. */
F13AchCasual f13_ach_casual_reasons(void);

#ifdef __cplusplus
}
#endif
