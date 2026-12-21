/* Focused host test for the Friday the 13th achievement watcher.
 * Stubs the machine RAM and the SDK so every tracker transition can be fed
 * directly, without a ROM or RecompLauncher. */
#include "f13_achievements.h"
#include "cyc_mod.h"
#include "rl_achievements.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint8_t ram[0x800];
static char events[64][32];
static int event_count;
static int checked;
static int save_loaded_calls;
static int casual_calls;
static char casual_reason[32];

uint8_t cyc_mod_peek(uint16_t address)
{
    return address < sizeof ram ? ram[address] : 0;
}

bool cyc_mod_isolated(void)
{
    return false;
}

void rl_ach_set_info(const char *game_id, const char *version)
{
    (void)game_id;
    (void)version;
}

int rl_ach_init(const char *console, rl_ach_read_fn read, void *ud)
{
    (void)console;
    (void)read;
    (void)ud;
    return 1;
}

void rl_ach_frame(void) {}

void rl_ach_event(const char *name)
{
    if (event_count < (int)(sizeof events / sizeof events[0]))
        snprintf(events[event_count++], sizeof events[0], "%s", name);
}

void rl_ach_save_loaded(void) { save_loaded_calls++; }
void rl_ach_casual(const char *reason)
{
    casual_calls++;
    snprintf(casual_reason, sizeof casual_reason, "%s", reason ? reason : "");
}
void rl_ach_shutdown(void) {}

static int failures;
static void expect(const char *name);
static void expect_no_more(void);

static void base_ram(uint8_t hp)
{
    memset(ram, 0, sizeof ram);
    ram[0x0503] = 15;
    ram[0x0504] = 5;
    ram[0x0505] = hp;
    ram[0x0506] = 3;
    ram[0x0507] = 0;
    ram[0x0513] = 5;
    ram[0x0514] = 5;
    ram[0x0515] = 5;
    ram[0x051C] = 32;
    ram[0x0522] = 0;
    ram[0x0038] = 0;
}

static void begin_run(void)
{
    base_ram(0);
    event_count = checked = 0;
    save_loaded_calls = casual_calls = 0;
    f13_ach_power_on();
    f13_ach_frame();

    /* New game: setup map has health but no control yet. */
    base_ram(32);
    f13_ach_frame();
    expect_no_more();

    /* Intro message is mode 2 and must not fire arrival. */
    ram[0x0038] = 2;
    f13_ach_frame();
    expect_no_more();

    /* Outdoor play starts after the intro message. */
    ram[0x0038] = 1;
    f13_ach_frame();
    expect("arrive_at_camp");
}

static void expect(const char *name)
{
    if (checked >= event_count) {
        printf("FAIL: missing event %s\n", name);
        failures++;
        return;
    }
    if (strcmp(events[checked], name) != 0) {
        printf("FAIL: event %d is %s, expected %s\n", checked + 1, events[checked], name);
        failures++;
    }
    checked++;
}

static void expect_no_more(void)
{
    if (checked != event_count) {
        printf("FAIL: unexpected event %s\n", events[checked]);
        failures++;
    }
}

static void test_full_run(void)
{
    begin_run();

    ram[0x0517] = 1; f13_ach_frame(); expect("pickup_lighter");
    ram[0x0518] = 1; f13_ach_frame(); expect("pickup_flashlight");
    ram[0x051A] = 1; f13_ach_frame(); expect("pickup_key");
    ram[0x0519] = 1; f13_ach_frame();
    ram[0x051B] = 1; f13_ach_frame(); expect("get_sweater"); expect("collect_core_items");

    ram[0x0521] = 1; f13_ach_frame(); expect("light_first_fireplace");
    ram[0x0521] = 3; f13_ach_frame();
    ram[0x0521] = 7; f13_ach_frame(); expect("light_all_fireplaces");
    ram[0x0521] = 0; f13_ach_frame();
    ram[0x0521] = 7; f13_ach_frame();

    ram[0x051D] = 2; f13_ach_frame();
    ram[0x051D] = 3; f13_ach_frame(); expect("enter_woods");
    ram[0x051E] = 3; f13_ach_frame(); expect("enter_caves"); expect("explore_woods_and_caves");

    ram[0x0516] = 59; f13_ach_frame();
    ram[0x0516] = 60; f13_ach_frame(); expect("kill_60_zombies");

    ram[0x0506] = 0; f13_ach_frame(); expect("get_torch");
    ram[0x0506] = 2; f13_ach_frame(); expect("get_axe");
    ram[0x0506] = 4; f13_ach_frame();
    ram[0x0506] = 5; f13_ach_frame();
    ram[0x0506] = 1; f13_ach_frame(); expect("hold_all_weapons");

    /* Defeating Jason ends the night; the day advance alone is not the event. */
    ram[0x051C] = 0; f13_ach_frame(); expect("clear_day_1");
    ram[0x0522] = 1; ram[0x051C] = 32; f13_ach_frame(); expect_no_more();
    ram[0x051C] = 0; f13_ach_frame(); expect("clear_day_2");
    ram[0x0522] = 2; ram[0x051C] = 32; f13_ach_frame(); expect_no_more();
    ram[0x051C] = 0; f13_ach_frame(); expect("beat_game"); expect("win_all_counselors_alive");
    ram[0x0522] = 3; f13_ach_frame(); expect_no_more();

    f13_ach_frame();
    expect_no_more();

    /* New game after the win: the boot clear zeroes health, then the setup
     * map gives health back and play mode starts after the intro. */
    base_ram(0); f13_ach_frame(); expect_no_more();
    base_ram(32); f13_ach_frame(); expect_no_more();
    ram[0x0038] = 1; f13_ach_frame(); expect("arrive_at_camp");
    expect_no_more();
}

static void test_lone_survivor(void)
{
    begin_run();
    ram[0x0504] = 0; f13_ach_frame();
    ram[0x051C] = 0; f13_ach_frame(); expect("clear_day_1");
    ram[0x0522] = 1; ram[0x051C] = 32; f13_ach_frame(); expect_no_more();
    ram[0x051C] = 0; f13_ach_frame(); expect("clear_day_2");
    ram[0x0522] = 2; ram[0x051C] = 32; f13_ach_frame(); expect_no_more();
    ram[0x051C] = 0; f13_ach_frame(); expect("beat_game"); expect("win_lone_survivor");
    expect_no_more();
}

static void test_state_load(void)
{
    base_ram(0);
    event_count = checked = 0;
    save_loaded_calls = casual_calls = 0;
    casual_reason[0] = '\0';
    f13_ach_power_on();
    f13_ach_frame();

    /* A loaded mid-game state must not fire old pickups or the start event. */
    ram[0x0505] = 32;
    ram[0x0504] = 4;
    ram[0x0517] = 1;
    ram[0x051D] = 3;
    ram[0x0521] = 7;
    ram[0x0522] = 1;
    ram[0x0038] = 1;
    f13_ach_state_loaded();
    f13_ach_frame();
    expect_no_more();
    if (save_loaded_calls != 1 || casual_calls != 1) {
        printf("FAIL: state load did not mark the session Casual\n");
        failures++;
    }
    if (strcmp(casual_reason, "save_state") != 0 ||
        f13_ach_casual_reasons() != F13_ACH_CASUAL_SAVE_STATE) {
        printf("FAIL: state load did not record the save_state reason\n");
        failures++;
    }

    /* Live progress after the load still reports new transitions. */
    ram[0x051A] = 1; f13_ach_frame(); expect("pickup_key");
    ram[0x051C] = 0; f13_ach_frame(); expect("clear_day_2");
    ram[0x0522] = 2; ram[0x051C] = 32; f13_ach_frame(); expect_no_more();
    ram[0x051C] = 0; f13_ach_frame(); expect("beat_game");
    expect_no_more();
}

static void test_loaded_day_end_state(void)
{
    base_ram(0);
    event_count = checked = 0;
    save_loaded_calls = casual_calls = 0;
    f13_ach_power_on();
    f13_ach_frame();

    /* Loading the ending screen has already finished the night. */
    base_ram(32);
    ram[0x0504] = 1;
    ram[0x051C] = 0;
    ram[0x0522] = 2;
    ram[0x0038] = 2;
    f13_ach_state_loaded();
    f13_ach_frame();
    ram[0x0522] = 3;
    f13_ach_frame();
    expect_no_more();
}

static void test_counselor_switch_no_repeats(void)
{
    begin_run();
    ram[0x0517] = 1; f13_ach_frame(); expect("pickup_lighter");
    ram[0x0518] = 1; f13_ach_frame(); expect("pickup_flashlight");
    ram[0x051A] = 1; f13_ach_frame(); expect("pickup_key");
    ram[0x0519] = 1; f13_ach_frame();
    ram[0x051B] = 1; f13_ach_frame(); expect("get_sweater"); expect("collect_core_items");
    ram[0x0521] = 1; f13_ach_frame(); expect("light_first_fireplace");
    ram[0x051D] = 3; f13_ach_frame(); expect("enter_woods");
    ram[0x051E] = 3; f13_ach_frame(); expect("enter_caves"); expect("explore_woods_and_caves");
    ram[0x0516] = 60; f13_ach_frame(); expect("kill_60_zombies");
    ram[0x0506] = 0; f13_ach_frame(); expect("get_torch");
    ram[0x0506] = 2; f13_ach_frame(); expect("get_axe");

    /* Switch to counselor 1, who has none of that progress yet. */
    ram[0x0507] = 1;
    ram[0x0517] = ram[0x0518] = ram[0x0519] = ram[0x051A] = ram[0x051B] = 0;
    ram[0x0521] = 0;
    ram[0x051D] = ram[0x051E] = 0;
    ram[0x0516] = 0;
    ram[0x0506] = 3;
    f13_ach_frame();
    expect_no_more();

    /* Switching to a counselor with higher saved counters is not a new event. */
    ram[0x0507] = 2;
    ram[0x0517] = ram[0x0518] = ram[0x0519] = ram[0x051A] = ram[0x051B] = 1;
    ram[0x0521] = 7;
    ram[0x051D] = ram[0x051E] = 3;
    ram[0x0516] = 60;
    ram[0x0506] = 0;
    f13_ach_frame();
    expect_no_more();

    /* Switch back to counselor 0: old items and progress must stay quiet. */
    ram[0x0507] = 0;
    ram[0x0517] = ram[0x0518] = ram[0x0519] = ram[0x051A] = ram[0x051B] = 1;
    ram[0x0521] = 1;
    ram[0x051D] = ram[0x051E] = 3;
    ram[0x0516] = 60;
    ram[0x0506] = 0;
    f13_ach_frame();
    expect_no_more();
}

static void test_mid_death_state_load(void)
{
    base_ram(0);
    event_count = checked = 0;
    save_loaded_calls = casual_calls = 0;
    f13_ach_power_on();
    f13_ach_frame();

    /* A loaded state can be in a run while the active counselor has 0 health. */
    ram[0x0504] = 4;
    ram[0x0522] = 1;
    ram[0x0517] = 1;
    f13_ach_state_loaded();
    f13_ach_frame();
    expect_no_more();

    ram[0x0505] = 32;
    ram[0x0507] = 1;
    f13_ach_frame();
    expect_no_more();

    ram[0x051C] = 0;
    f13_ach_frame();
    expect("clear_day_2");
    ram[0x0522] = 2; ram[0x051C] = 32;
    f13_ach_frame();
    expect_no_more();
    ram[0x051C] = 0;
    f13_ach_frame();
    expect("beat_game");
    expect_no_more();
}

static void test_game_over_and_retry(void)
{
    begin_run();
    ram[0x0504] = 0xFF; f13_ach_frame();
    ram[0x0505] = 0; f13_ach_frame();
    base_ram(0); f13_ach_frame();
    base_ram(32); f13_ach_frame(); expect_no_more();
    ram[0x0038] = 1; f13_ach_frame(); expect("arrive_at_camp");
    expect_no_more();
}

static void test_pending_cancel_and_children_game_over(void)
{
    base_ram(0);
    event_count = checked = 0;
    save_loaded_calls = casual_calls = 0;
    f13_ach_power_on();
    f13_ach_frame();

    /* Pending arrival drops if health returns to 0 before play starts. */
    base_ram(32); f13_ach_frame(); expect_no_more();
    base_ram(0); f13_ach_frame(); expect_no_more();

    /* Losing all children is a game over; the next new game still arrives. */
    begin_run();
    ram[0x0503] = 0; f13_ach_frame(); expect_no_more();
    base_ram(0); f13_ach_frame(); expect_no_more();
    base_ram(32); f13_ach_frame(); expect_no_more();
    ram[0x0038] = 1; f13_ach_frame(); expect("arrive_at_camp");
    expect_no_more();
}

static void test_casual_reasons(void)
{
    base_ram(0);
    event_count = checked = 0;
    save_loaded_calls = casual_calls = 0;
    casual_reason[0] = '\0';
    f13_ach_power_on();
    f13_ach_frame();

    if (f13_ach_casual_reasons() != F13_ACH_CASUAL_NONE) {
        printf("FAIL: new session starts with no Casual reason\n");
        failures++;
    }

    /* A rewind restores an older state: no old events, reason rewind. */
    base_ram(32);
    ram[0x0038] = 1;
    ram[0x0517] = 1;
    ram[0x0521] = 7;
    ram[0x0522] = 1;
    f13_ach_rewind_loaded();
    f13_ach_frame();
    expect_no_more();
    if (save_loaded_calls != 1 || casual_calls != 1 ||
        strcmp(casual_reason, "rewind") != 0 ||
        f13_ach_casual_reasons() != F13_ACH_CASUAL_REWIND) {
        printf("FAIL: rewind did not mark the session Casual with reason rewind\n");
        failures++;
    }
    /* Live progress after the rewind still reports new transitions. */
    ram[0x051A] = 1;
    f13_ach_frame();
    expect("pickup_key");
    expect_no_more();

    f13_ach_state_loaded();
    if (casual_calls != 2 || strcmp(casual_reason, "save_state") != 0 ||
        f13_ach_casual_reasons() !=
            (F13_ACH_CASUAL_REWIND | F13_ACH_CASUAL_SAVE_STATE)) {
        printf("FAIL: save-state load adds the save_state reason\n");
        failures++;
    }

    f13_ach_cheat_used();
    if (casual_calls != 3 || strcmp(casual_reason, "cheats") != 0 ||
        f13_ach_casual_reasons() != F13_ACH_CASUAL_ALL) {
        printf("FAIL: cheat use adds the cheats reason\n");
        failures++;
    }

    /* Frames keep the reasons; power-on clears them. */
    f13_ach_frame();
    if (f13_ach_casual_reasons() != F13_ACH_CASUAL_ALL) {
        printf("FAIL: Casual reasons did not survive a frame\n");
        failures++;
    }
    f13_ach_power_on();
    if (f13_ach_casual_reasons() != F13_ACH_CASUAL_NONE) {
        printf("FAIL: power-on did not clear the Casual reasons\n");
        failures++;
    }
}

int main(void)
{
    test_full_run();
    test_lone_survivor();
    test_state_load();
    test_loaded_day_end_state();
    test_counselor_switch_no_repeats();
    test_mid_death_state_load();
    test_game_over_and_retry();
    test_pending_cancel_and_children_game_over();
    test_casual_reasons();
    if (failures) {
        printf("FAIL: %d checks failed\n", failures);
        return 1;
    }
    printf("PASS: all achievement transitions passed\n");
    return 0;
}
