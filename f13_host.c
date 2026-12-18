/*
 * f13_host.c - host additions for Friday the 13th Recomp.
 *
 * Display: ask SDL for per-monitor DPI awareness and pixel coordinates before
 * SDL initializes. recomp-ui's launcher sets the same two hints for its own
 * window; setting them here too means the game window renders at the display's
 * real pixel size (for example 3840x2160 on a 4K display with Windows display
 * scaling above 100%) even when the built-in launcher is skipped.
 *
 * Achievements: f13_achievements.c watches the game's RAM and sends named
 * Recomp Achievements events to RecompLauncher. It does not change the game.
 */
#include "cyc_host_extras.h"
#include "f13_achievements.h"

#ifdef CYC_WITH_SDL
#include <SDL.h>

#if defined(_MSC_VER)
#pragma section(".CRT$XCU", long, read)
static void f13_dpi_hints(void);
__declspec(allocate(".CRT$XCU")) static void (*f13_dpi_hints_ctor)(void) = f13_dpi_hints;
static void f13_dpi_hints(void)
#else
__attribute__((constructor)) static void f13_dpi_hints(void)
#endif
{
    SDL_SetHint("SDL_WINDOWS_DPI_AWARENESS", "permonitorv2");
    SDL_SetHint("SDL_WINDOWS_DPI_SCALING", "0");
}
#endif

static void host_power_on(void *ctx)
{
    (void)ctx;
    f13_ach_power_on();
}

static void host_frame_begin(void *ctx)
{
    (void)ctx;
    f13_ach_frame();
}

static void host_state_loaded(void *ctx)
{
    (void)ctx;
    f13_ach_state_loaded();
}

const CycHostExtras *cyc_host_extras(void)
{
    static const CycHostExtras extras = {
        .power_on = host_power_on,
        .frame_begin = host_frame_begin,
        .state_loaded = host_state_loaded,
    };
    return &extras;
}
