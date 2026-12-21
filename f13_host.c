/*
 * f13_host.c - host additions for Friday the 13th Recomp.
 *
 * SDL hints: set these before SDL initializes.
 * - Display: ask SDL for per-monitor DPI awareness and pixel coordinates.
 *   recomp-ui's launcher sets the same two hints for its own window; setting
 *   them here too means the game window renders at the display's real pixel
 *   size (for example 3840x2160 on a 4K display with Windows display scaling
 *   above 100%) even when the built-in launcher is skipped.
 * - Controllers (Windows): turn off SDL's RAWINPUT joystick backend. SDL's
 *   Windows HIDAPI skips XInput device paths ("&ig_"), so Xbox pads such as
 *   the Xbox One S Controller over Bluetooth (GUID
 *   030044f05e040000e002000000007200) go through RAWINPUT, which can report
 *   no buttons or sticks. With RAWINPUT off SDL uses XInput for Xbox pads.
 *   DualSense and Switch Pro pads use HIDAPI and do not change. SDL_Quit()
 *   clears the hint table, so the value is also put in the environment to
 *   stay active when a new session starts in the same process.
 *
 * Achievements: f13_achievements.c watches the game's RAM and sends named
 * Recomp Achievements events to RecompLauncher. It does not change the game.
 *
 * Cheats: f13_cheats.c adds a session-only Cheats section to the in-game menu.
 * Nothing changes unless a cheat is turned on or applied there.
 *
 * Rewind restores a snapshot through the same state_loaded hook as a
 * save-state load. The state browser reports the mode it is in while it
 * restores, so the achievement watcher can tell a rewind from a save state.
 */
#include "cyc_host_extras.h"
#include "f13_achievements.h"
#include "f13_cheats.h"

#ifdef CYC_WITH_RECOMP_UI
#include "cyc_state_ui.h"
#include <string.h>
#endif

#ifdef CYC_WITH_SDL
#include <SDL.h>

#if defined(_MSC_VER)
#pragma section(".CRT$XCU", long, read)
static void f13_sdl_hints(void);
__declspec(allocate(".CRT$XCU")) static void (*f13_sdl_hints_ctor)(void) = f13_sdl_hints;
static void f13_sdl_hints(void)
#else
__attribute__((constructor)) static void f13_sdl_hints(void)
#endif
{
    SDL_SetHint("SDL_WINDOWS_DPI_AWARENESS", "permonitorv2");
    SDL_SetHint("SDL_WINDOWS_DPI_SCALING", "0");
#ifdef _WIN32
    /* SDL_Quit() clears the hint table. Keep the value in the environment so
     * a later SDL_Init in the same process still skips RAWINPUT. An existing
     * user environment value is kept, and SDL_SetHint then does nothing. */
    SDL_setenv("SDL_JOYSTICK_RAWINPUT", "0", 0);
    SDL_SetHint("SDL_JOYSTICK_RAWINPUT", "0");
#endif
}
#endif

static void host_power_on(void *ctx)
{
    (void)ctx;
    f13_cheats_power_on();
    f13_ach_power_on();
}

static void host_frame_begin(void *ctx)
{
    (void)ctx;
    f13_cheats_frame();
    f13_ach_frame();
}

static void host_frame_end(void *ctx)
{
    (void)ctx;
    f13_cheats_frame_end();
}

static bool host_state_is_rewind(void)
{
#ifdef CYC_WITH_RECOMP_UI
    char status[256];
    cyc_state_ui_status(status, sizeof(status));
    return strstr(status, "\"state_panel\":\"rewind\"") != NULL;
#else
    return false;
#endif
}

static void host_state_loaded(void *ctx)
{
    (void)ctx;
    if (host_state_is_rewind())
        f13_ach_rewind_loaded();
    else
        f13_ach_state_loaded();
}

const CycHostExtras *cyc_host_extras(void)
{
    static const CycHostExtras extras = {
        .power_on = host_power_on,
        .frame_begin = host_frame_begin,
        .frame_end = host_frame_end,
        .state_loaded = host_state_loaded,
#ifdef CYC_WITH_RECOMP_UI
        .menu_items = f13_cheat_menu_items,
        .menu_item_count = F13_CHEAT_MENU_ITEM_COUNT,
        .menu_callbacks = &f13_cheat_menu_callbacks,
#endif
    };
    return &extras;
}
