/* Focused host test for the Friday the 13th cheat menu.
 * Stubs machine RAM and Recomp Achievements so cheat pokes, menu callbacks
 * and Casual marking can be fed directly, without a ROM or RecompLauncher.
 * Compile with -DCYC_WITH_RECOMP_UI to include the menu row tests. */
#include "f13_achievements.h"
#include "f13_cheats.h"
#include "cyc_host_extras.h"
#include "cyc_mod.h"
#include "rl_achievements.h"

#ifdef CYC_WITH_RECOMP_UI
#include "cyc_state_ui.h"
#include "recomp_runtime_ui.h"
#endif

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint8_t ram[0x800];
static int checked;
static int casual_calls;
static char casual_reason[32];
static int poke_calls;

uint8_t cyc_mod_peek(uint16_t address)
{
    return address < sizeof ram ? ram[address] : 0;
}

bool cyc_mod_peek_ok(uint16_t address, uint8_t *value)
{
    if (address >= sizeof ram) return false;
    *value = ram[address];
    return true;
}

bool cyc_mod_poke(uint16_t address, uint8_t value)
{
    if (address >= sizeof ram) return false;
    ram[address] = value;
    poke_calls++;
    return true;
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
void rl_ach_event(const char *name) { (void)name; }
void rl_ach_save_loaded(void) {}

void rl_ach_casual(const char *reason)
{
    casual_calls++;
    snprintf(casual_reason, sizeof casual_reason, "%s", reason ? reason : "");
}

void rl_ach_shutdown(void) {}

#ifdef CYC_WITH_RECOMP_UI
/* f13_host.c routes state_loaded through the engine state panel mode. */
static char ui_status[160] = "\"state_panel\":\"closed\"";

void cyc_state_ui_status(char *out, size_t n)
{
    snprintf(out, n, "%s", ui_status);
}
#endif

static int failures;

static void check(bool ok, const char *name)
{
    checked++;
    if (!ok) {
        printf("FAIL: %s\n", name);
        failures++;
    }
}

static void base_run(uint8_t hp)
{
    unsigned i;
    memset(ram, 0, sizeof ram);
    ram[0x0038] = 1;
    ram[0x0503] = 15;
    ram[0x0504] = 5;
    ram[0x0505] = hp;
    ram[0x0506] = 3;
    ram[0x0507] = 0;
    ram[0x0522] = 0;
    ram[0x0513] = ram[0x0514] = ram[0x0515] = 5;
    for (i = 0; i < 6; i++) {
        ram[0x0738 + i] = 32;
        ram[0x0748 + i] = 0;
    }
    casual_calls = 0;
    casual_reason[0] = '\0';
    poke_calls = 0;
    f13_cheats_power_on();
    f13_ach_power_on();
}

static void test_title_and_inactive(void)
{
    uint8_t hp = 0;

    base_run(0);
    check(!f13_cheats_in_play(), "title screen is not active play");
    f13_cheats_set_infinite_health(true);
    check(casual_calls == 1 && strcmp(casual_reason, "cheats") == 0,
          "enabling a cheat marks the session Casual with reason cheats");
    check(ram[0x0505] == 0, "title screen health is untouched");
    f13_cheats_frame();
    check(ram[0x0505] == 0 && ram[0x0578] == 0,
          "infinite health does nothing outside active play");

    check(f13_cheats_set_weapon(F13_CHEAT_WEAPON_PITCHFORK), "weapon accepts pitchfork");
    check(ram[0x0506] == 3 && ram[0x057B] == 0,
          "weapon override does nothing outside active play");
    f13_cheats_frame();
    check(ram[0x0506] == 3, "frame does not override weapon outside active play");

    check(!f13_cheats_give_items(), "give items returns false outside active play");
    check(ram[0x0517] == 0 && ram[0x0518] == 0 && ram[0x0519] == 0 &&
          ram[0x051A] == 0 && ram[0x051B] == 0,
          "give items leaves inventory untouched outside active play");

    /* The setup map has health and counters but mode 0, so cheats wait for
     * outdoor or building play. */
    base_run(32);
    ram[0x0038] = 0;
    check(!f13_cheats_in_play(), "setup map is not active play");
    f13_cheats_set_infinite_health(true);
    ram[0x0505] = 10;
    f13_cheats_frame();
    f13_cheats_frame_end();
    check(ram[0x0505] == 10, "infinite health waits on the setup map");
    check(!f13_cheats_give_items(), "give items waits on the setup map");
    check(ram[0x0519] == 0, "give items leaves inventory alone on the setup map");

    /* Building play/message mode 2 is active play. */
    base_run(32);
    ram[0x0038] = 2;
    check(f13_cheats_in_play(), "building/message mode is active play");

    /* Game over and ending screens use the same active-play window. */
    base_run(32);
    ram[0x0504] = 0xFF;
    f13_cheats_set_infinite_health(true);
    hp = ram[0x0505];
    f13_cheats_frame();
    check(ram[0x0505] == hp, "infinite health stops on game over");
    base_run(32);
    ram[0x0522] = 3;
    f13_cheats_set_infinite_health(true);
    hp = ram[0x0505];
    f13_cheats_frame();
    check(ram[0x0505] == hp, "infinite health stops after the win");
}

static void test_infinite_health(void)
{
    uint8_t before_pokes;

    base_run(24);
    ram[0x0738] = 20;
    ram[0x074A] = 0x80;   /* counselor 2 unavailable */
    ram[0x073A] = 0;
    f13_cheats_set_infinite_health(true);
    check(ram[0x0505] == 32 && ram[0x0578] == 1,
          "enabling infinite health fills health and refreshes the bar");

    ram[0x0739] = 10;      /* alarm or trapped-counselor damage */
    ram[0x0578] = 0;
    poke_calls = 0;
    f13_cheats_frame();
    check(ram[0x0505] == 32 && ram[0x0578] == 0 &&
          ram[0x0738] == 32 && ram[0x0739] == 32 && ram[0x073B] == 32,
          "infinite health keeps live and stored health full");
    check(ram[0x073A] == 0, "infinite health skips unavailable counselors");
    check(poke_calls == 1, "infinite health only writes stored slots that changed");

    /* Damage during a frame is restored on the next frame. */
    ram[0x0505] = 8;
    ram[0x0578] = 0;
    f13_cheats_frame();
    check(ram[0x0505] == 32 && ram[0x0578] == 1,
          "infinite health restores damage on the next frame");

    /* Damage that lands during a frame is restored again at frame end. */
    ram[0x0505] = 6;
    ram[0x0578] = 0;
    ram[0x0739] = 4;
    f13_cheats_frame_end();
    check(ram[0x0505] == 32 && ram[0x0578] == 1 && ram[0x0739] == 32,
          "frame end restores live and stored damage before presentation");

    /* A dead active counselor (health 0) is not revived. */
    ram[0x0505] = 0;
    ram[0x0578] = 0;
    before_pokes = (uint8_t)poke_calls;
    f13_cheats_frame();
    check(ram[0x0505] == 0 && ram[0x0578] == 0 && poke_calls == before_pokes,
          "infinite health does not revive a zero-health counselor");

    f13_cheats_set_infinite_health(false);
    ram[0x0505] = 12;
    f13_cheats_frame();
    check(ram[0x0505] == 12, "turning infinite health off stops the refill");
}

static void test_weapon_override(void)
{
    base_run(32);
    check(f13_cheats_set_weapon(F13_CHEAT_WEAPON_KNIFE), "weapon accepts knife");
    check(casual_calls == 1 && strcmp(casual_reason, "cheats") == 0,
          "selecting a weapon marks the session Casual");
    check(ram[0x0506] == 1 && ram[0x057B] == 1,
          "knife maps to weapon 1 and refreshes the icon");

    ram[0x0506] = 0;
    ram[0x057B] = 0;
    f13_cheats_frame();
    check(ram[0x0506] == 1 && ram[0x057B] == 1,
          "weapon override reapplies after the game changes weapons");

    check(f13_cheats_set_weapon(F13_CHEAT_WEAPON_PITCHFORK), "weapon accepts pitchfork");
    check(ram[0x0506] == 5 && casual_calls == 1,
          "pitchfork maps to weapon 5 with one Casual mark per session");
    ram[0x0506] = 4;
    f13_cheats_frame();
    check(ram[0x0506] == 5, "weapon override reapplies to the active counselor");

    check(f13_cheats_set_weapon(F13_CHEAT_WEAPON_NORMAL), "weapon accepts normal");
    check(casual_calls == 1, "normal does not add another Casual mark");
    ram[0x0506] = 2;
    f13_cheats_frame();
    check(ram[0x0506] == 2, "normal stops overriding the game's weapon");

    check(!f13_cheats_set_weapon((F13CheatWeapon)-1), "negative weapon is rejected");
    check(!f13_cheats_set_weapon(F13_CHEAT_WEAPON_COUNT), "out-of-range weapon is rejected");
    check(f13_cheats_weapon() == F13_CHEAT_WEAPON_NORMAL,
          "rejected weapon leaves the current choice alone");
}

static void test_give_items(void)
{
    base_run(32);
    ram[0x0038] = 2;       /* building play */
    ram[0x0519] = 2;       /* vitamins top up to 9 */
    ram[0x051F] = 0x01;    /* keep unrelated progress bit */
    ram[0x0520] = 0x02;    /* keep unrelated progress bit */
    check(f13_cheats_give_items(), "give items succeeds during play");
    check(ram[0x0517] == 1, "give items adds the lighter");
    check(ram[0x0518] == 1, "give items adds the flashlight");
    check(ram[0x0519] == 9, "give items tops up vitamins to 9");
    check(ram[0x051A] == 1, "give items adds the key");
    check(ram[0x051B] == 1, "give items adds the sweater");
    check(ram[0x051F] == 0x81, "keep items sets the key progress bit only");
    check(ram[0x0520] == 0x03, "give items sets the flashlight progress bit only");
    check(ram[0x05BA] == 1, "give items requests the item HUD refresh");
    check(casual_calls == 1 && strcmp(casual_reason, "cheats") == 0,
          "give items marks the session Casual");

    /* A second press when everything is already granted is quiet. */
    ram[0x05BA] = 0;
    poke_calls = 0;
    check(f13_cheats_give_items(), "give items still succeeds when already full");
    check(poke_calls == 0 && ram[0x05BA] == 0 && casual_calls == 1,
          "give items writes nothing and adds no Casual mark when already full");

    base_run(32);
    ram[0x0503] = 0;
    check(!f13_cheats_give_items(), "give items returns false after all children are gone");
    check(ram[0x0519] == 0 && ram[0x05BA] == 0,
          "give items does nothing after all children are gone");
}

static void test_reset(void)
{
    base_run(20);
    f13_cheats_set_infinite_health(true);
    f13_cheats_set_weapon(F13_CHEAT_WEAPON_AXE);
    check(casual_calls == 1, "two cheat uses send one Casual mark per session");
    check(ram[0x0505] == 32 && ram[0x0506] == 2, "cheats applied before reset");

    f13_cheats_reset();
    check(!f13_cheats_infinite_health() && f13_cheats_weapon() == F13_CHEAT_WEAPON_NORMAL,
          "reset clears both cheat choices");
    check(casual_calls == 1, "reset adds no Casual mark");
    check(f13_ach_casual_reasons() == F13_ACH_CASUAL_CHEATS,
          "reset cheats keeps the session Casual marker");
    ram[0x0505] = 14;
    ram[0x0506] = 4;
    f13_cheats_frame();
    check(ram[0x0505] == 14 && ram[0x0506] == 4,
          "frame leaves health and weapon alone after reset");

    f13_cheats_power_on();
    f13_ach_power_on();
    check(!f13_cheats_infinite_health() && f13_cheats_weapon() == F13_CHEAT_WEAPON_NORMAL,
          "power-on clears both cheat choices");
    check(f13_ach_casual_reasons() == F13_ACH_CASUAL_NONE,
          "power-on clears the session Casual marker");
    f13_cheats_set_infinite_health(true);
    check(casual_calls == 2, "a later power-on session sends Casual again");
    check(f13_ach_casual_reasons() == F13_ACH_CASUAL_CHEATS,
          "the new power-on session records the cheats reason");
}

static void test_casual_reasons(void)
{
    base_run(32);
    check(f13_ach_casual_reasons() == F13_ACH_CASUAL_NONE,
          "a new session starts with no Casual reason");

    f13_ach_state_loaded();
    check(casual_calls == 1 && strcmp(casual_reason, "save_state") == 0 &&
          f13_ach_casual_reasons() == F13_ACH_CASUAL_SAVE_STATE,
          "save-state load records the save_state reason");

    f13_ach_rewind_loaded();
    check(casual_calls == 2 && strcmp(casual_reason, "rewind") == 0 &&
          f13_ach_casual_reasons() ==
              (F13_ACH_CASUAL_SAVE_STATE | F13_ACH_CASUAL_REWIND),
          "rewind records the rewind reason");

    f13_cheats_set_infinite_health(true);
    check(casual_calls == 3 && strcmp(casual_reason, "cheats") == 0 &&
          f13_ach_casual_reasons() == F13_ACH_CASUAL_ALL,
          "a cheat adds the cheats reason to the session marker");

    base_run(32);
    check(f13_ach_casual_reasons() == F13_ACH_CASUAL_NONE,
          "the next power-on clears all Casual reasons");
}

#ifdef CYC_WITH_RECOMP_UI
static void set_ui_status(const char *panel)
{
    snprintf(ui_status, sizeof ui_status,
             "\"state_panel\":\"%s\",\"state_slot\":1,\"rewind_count\":3,"
             "\"rewind_frame\":1185,\"rewind_enabled\":true", panel);
}

static void test_host_state_loaded_route(void)
{
    const CycHostExtras *x = cyc_host_extras();

    base_run(32);
    set_ui_status("rewind");
    x->state_loaded(NULL);
    check(casual_calls == 1 && strcmp(casual_reason, "rewind") == 0 &&
          f13_ach_casual_reasons() == F13_ACH_CASUAL_REWIND,
          "host routes the rewind panel mode to the rewind reason");

    base_run(32);
    set_ui_status("states");
    x->state_loaded(NULL);
    check(casual_calls == 1 && strcmp(casual_reason, "save_state") == 0 &&
          f13_ach_casual_reasons() == F13_ACH_CASUAL_SAVE_STATE,
          "host routes the save-state browser mode to the save_state reason");

    base_run(32);
    set_ui_status("closed");
    x->state_loaded(NULL);
    check(casual_calls == 1 && strcmp(casual_reason, "save_state") == 0 &&
          f13_ach_casual_reasons() == F13_ACH_CASUAL_SAVE_STATE,
          "host routes a direct state load to the save_state reason");
}
#endif

#ifdef CYC_WITH_RECOMP_UI
static const RecompRuntimeUiItem *find_item(const char *key)
{
    size_t i;
    for (i = 0; i < f13_cheat_menu_item_count; i++)
        if (strcmp(f13_cheat_menu_items[i].key, key) == 0)
            return &f13_cheat_menu_items[i];
    return NULL;
}

static void test_menu_rows(void)
{
    const RecompRuntimeUiItem *casual;
    const RecompRuntimeUiItem *health;
    const RecompRuntimeUiItem *weapon;
    const RecompRuntimeUiItem *items;
    const RecompRuntimeUiItem *reset;
    const RecompRuntimeUiCallbacks *cb = &f13_cheat_menu_callbacks;
    int value = -1;

    base_run(32);
    check(f13_cheat_menu_item_count == 5, "cheat menu has five rows");
    casual = find_item("f13.cheats.casual");
    health = find_item("f13.cheats.infinite_health");
    weapon = find_item("f13.cheats.weapon");
    items = find_item("f13.cheats.give_items");
    reset = find_item("f13.cheats.reset");
    check(casual && health && weapon && items && reset,
          "all cheat keys including the Casual marker are present");
    if (!casual || !health || !weapon || !items || !reset) return;

    check(f13_cheat_menu_items[0].key &&
          strcmp(f13_cheat_menu_items[0].key, "f13.cheats.casual") == 0,
          "the Casual marker is the first row on the Cheats page");
    check(strcmp(casual->section, "Cheats") == 0 &&
          strcmp(health->section, "Cheats") == 0 &&
          strcmp(weapon->section, "Cheats") == 0 &&
          strcmp(items->section, "Cheats") == 0 &&
          strcmp(reset->section, "Cheats") == 0,
          "cheat rows share the Cheats section");
    check(casual->type == RECOMP_RUNTIME_UI_CHOICE &&
          health->type == RECOMP_RUNTIME_UI_BOOL &&
          weapon->type == RECOMP_RUNTIME_UI_CHOICE &&
          items->type == RECOMP_RUNTIME_UI_ACTION &&
          reset->type == RECOMP_RUNTIME_UI_ACTION,
          "marker is a choice and cheat row types are bool, choice, action, action");
    check(casual->minimum == 0 && casual->maximum == 7 && casual->step == 1 &&
          casual->choice_values == NULL && casual->choice_count == 8 &&
          casual->choices &&
          strcmp(casual->choices[0], "Ranked") == 0 &&
          strcmp(casual->choices[1], "Casual: cheats") == 0 &&
          strcmp(casual->choices[2], "Casual: save state") == 0 &&
          strcmp(casual->choices[3], "Casual: cheats, save state") == 0 &&
          strcmp(casual->choices[4], "Casual: rewind") == 0 &&
          strcmp(casual->choices[5], "Casual: cheats, rewind") == 0 &&
          strcmp(casual->choices[6], "Casual: save state, rewind") == 0 &&
          strcmp(casual->choices[7], "Casual: cheats, save state, rewind") == 0,
          "marker choices cover Ranked and each Casual reason combination");
    check(weapon->minimum == 0 && weapon->maximum == 6 && weapon->choice_values == NULL,
          "weapon choices use the contiguous 0-6 range");
    check(weapon->choice_count == 7 && weapon->choices &&
          strcmp(weapon->choices[0], "Normal") == 0 &&
          strcmp(weapon->choices[6], "Pitchfork") == 0,
          "weapon choices cover Normal through Pitchfork");
    check(strncmp(health->key, "cyc.", 4) != 0 &&
          strncmp(health->key, "display.", 8) != 0 &&
          strncmp(health->key, "graphics.", 9) != 0 &&
          strncmp(health->key, "audio.", 6) != 0 &&
          strncmp(health->key, "system.", 7) != 0,
          "game cheat keys are not reserved host keys");

    check(cb->get_value && cb->set_value && cb->run_action && cb->is_enabled &&
          cb->save == NULL,
          "cheat menu callbacks are wired without host persistence");
    if (!cb->get_value || !cb->set_value || !cb->run_action || !cb->is_enabled)
        return;
    check(cb->is_enabled(NULL, items) == 1 && cb->is_enabled(NULL, health) == 1 &&
          cb->is_enabled(NULL, weapon) == 1 && cb->is_enabled(NULL, reset) == 1 &&
          cb->is_enabled(NULL, casual) == 0,
          "cheat rows are enabled during active play and the marker is read-only");

    check(cb->get_value(NULL, casual, &value) && value == 0,
          "Casual marker starts at Ranked");
    check(!cb->set_value(NULL, casual, 1) &&
          cb->get_value(NULL, casual, &value) && value == 0,
          "the Casual marker cannot be changed");
    check(cb->get_value(NULL, health, &value) && value == 0,
          "infinite health starts off");
    check(cb->set_value(NULL, health, 1), "menu turns infinite health on");
    check(cb->get_value(NULL, health, &value) && value == 1,
          "menu reports infinite health on");
    check(cb->get_value(NULL, weapon, &value) && value == 0,
          "weapon starts at Normal");
    check(cb->set_value(NULL, weapon, 5), "menu selects Machete");
    check(cb->get_value(NULL, weapon, &value) && value == 5,
          "menu reports Machete");
    check(!cb->set_value(NULL, weapon, 7), "menu rejects weapon index 7");
    check(casual_calls == 1, "menu cheat changes mark Casual once per session");
    check(cb->get_value(NULL, casual, &value) && value == F13_ACH_CASUAL_CHEATS,
          "Casual marker reports the cheats reason after a menu cheat change");

    f13_ach_state_loaded();
    check(cb->get_value(NULL, casual, &value) &&
          value == (F13_ACH_CASUAL_CHEATS | F13_ACH_CASUAL_SAVE_STATE),
          "Casual marker adds the save state reason");
    f13_ach_rewind_loaded();
    check(cb->get_value(NULL, casual, &value) && value == F13_ACH_CASUAL_ALL,
          "Casual marker adds the rewind reason");

    check(cb->run_action(NULL, items) == 1, "menu gives items during play");
    check(ram[0x0519] == 9 && ram[0x05BA] == 1,
          "menu item action fills inventory and refreshes HUD");
    check(cb->run_action(NULL, reset) == 1, "menu reset succeeds");
    check(cb->get_value(NULL, health, &value) && value == 0,
          "menu reset turns infinite health off");
    check(cb->get_value(NULL, weapon, &value) && value == 0,
          "menu reset returns weapon to Normal");

    base_run(0);
    check(cb->run_action(NULL, items) == 0, "menu item action fails outside play");
    check(cb->is_enabled(NULL, items) == 0 && cb->is_enabled(NULL, reset) == 1 &&
          cb->is_enabled(NULL, casual) == 0,
          "menu disables Give all items outside play but keeps Reset available");
    check(cb->get_value(NULL, casual, &value) && value == 0,
          "the new session's Casual marker is Ranked again");
}
#endif

int main(void)
{
    test_title_and_inactive();
    test_infinite_health();
    test_weapon_override();
    test_give_items();
    test_reset();
    test_casual_reasons();
#ifdef CYC_WITH_RECOMP_UI
    test_host_state_loaded_route();
    test_menu_rows();
#endif
    if (failures) {
        printf("FAIL: %d of %d checks failed\n", failures, checked);
        return 1;
    }
    printf("PASS: all %d cheat checks passed\n", checked);
    return 0;
}
