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

void f13_ach_power_on(void);
void f13_ach_frame(void);
void f13_ach_state_loaded(void);

/* Mark the rest of the session Casual because a cheat was enabled or applied. */
void f13_ach_cheat_used(void);

#ifdef __cplusplus
}
#endif
