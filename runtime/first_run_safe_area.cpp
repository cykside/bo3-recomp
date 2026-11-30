// The first run's safe-area screens: passed over, or set to the whole screen.
//
// A console on a television asks a new player once where the edges of the
// picture are (overscan), and the title keeps the HUD inside them. A phone's
// screen and a PC's window show every pixel, so the screens ask a question
// with one right answer: the whole screen.
//
// Modern Warfare 2 and 3 ask it on two screens after Brightness
// (`margin_horizontal`, then `margin_vertical`, whose A goes on to
// `offensive_warning`); Black Ops on one after the sound
// (`first_time_safe_area_adjust`, whose A goes on to the graphic content
// screen). Their menus' `open` goes through the title's Menus_Open (context,
// menu). When the safe-area screen is about to open, the screen the player's
// A on it would have opened is opened instead, and the console commands that
// screen's slider and A would have run are queued with the whole screen as
// the value: the profile option, its dvar, and the title's own command that
// copies the option into the profile. The player's next confirm (the content
// screen's) writes the profile, as on the console, so the next start skips
// the first run altogether. A profile that has been through the first run
// never opens these screens, so it keeps its own margins, and the Options
// menu's safe area is another menu, untouched. Black Ops' screen goes on by
// the game's language (loc_language), in Russian to a warning of its own;
// a game in Russian is left with its screen (a disc without Russian plays a
// Russian console in English and goes on to the content screen).
//
// Advanced Warfare's screen is Lua, whose way from Brightness to the next
// screen never leaves the script, and its A waits for a first press of a
// direction whatever the margins are. A first run's profile is given the
// margins at the whole screen and the flag the main menu sets on its first
// visit, so Start goes to the main menu, past Brightness and this screen.
//
// Black Ops III's profile is a save of its own (user_settings), loaded when
// Start is pressed; the title makes it for a new player and fills it with its
// defaults. Then the safe area is set to the whole screen with the title's
// `setprofile`, before its first-time flow reaches the screen, which opens
// with its arrows at the screen's edges and its Confirm keeps them.
//
// MW2_SAFE_AREA_SCREEN=1 leaves the screens as the console has them.
#include <ppc_recomp_shared.h>
#include "title.h"
#include "first_run_safe_area.h"
#include "console.h"
#include "env.h"
#include "log.h"
#include "kernel/kernel.h"

#include <atomic>
#include <cstdint>

namespace
{
    bool AsTheConsole()
    {
        static const bool console = env::Flag("MW2_SAFE_AREA_SCREEN");
        return console;
    }
}

namespace
{
    void WholeScreen()
    {
#ifdef T_SAFE_AREA_FRESH_PROFILE
        static std::atomic<bool> done{false};
        if (AsTheConsole() || done.exchange(true)) return;
        LOGI("menus: a first run; the safe area starts at the whole screen");
        console::RunNow(T_SAFE_AREA_FRESH_PROFILE);
#endif
    }
}

void safe_area::FreshProfile()
{
#ifndef T_SAFE_AREA_PROFILE_SAVE
    WholeScreen();
#endif
}

void safe_area::NewSave([[maybe_unused]] const std::string& name)
{
#ifdef T_SAFE_AREA_PROFILE_SAVE
    if (name == T_SAFE_AREA_PROFILE_SAVE) WholeScreen();
#endif
}

#if defined(T_Menus_Open) && defined(T_SAFE_AREA_MENU)

namespace
{
    // The title compares menu names with I_stricmp.
    bool SameName(const char* a, const char* b)
    {
        for (;; a++, b++)
        {
            const char x = (*a >= 'A' && *a <= 'Z') ? char(*a + 32) : *a;
            const char y = (*b >= 'A' && *b <= 'Z') ? char(*b + 32) : *b;
            if (x != y) return false;
            if (!x) return true;
        }
    }

    const char* MenuName(uint8_t* base, uint32_t menu)
    {
        const uint32_t name = menu ? PPC_LOAD_U32(menu + T_MENU_NAME) : 0;
        return name ? reinterpret_cast<const char*>(base + name) : "";
    }

    // Menus_FindByName's own walk of the context's loaded menus.
    uint32_t FindMenu(uint8_t* base, uint32_t context, const char* name)
    {
        const uint32_t count = PPC_LOAD_U32(context + T_UI_MENU_COUNT);
        for (uint32_t i = 0; i < count; i++)
        {
            const uint32_t menu = PPC_LOAD_U32(context + T_UI_MENUS + i * 4);
            if (SameName(MenuName(base, menu), name)) return menu;
        }
        return 0;
    }

    bool PassOver(uint8_t* base)
    {
        if (AsTheConsole()) return false;
#ifdef T_DATA_SafeAreaLanguageDvar
        // The game's language, not the console's: a disc without Russian
        // plays a Russian console in English, and goes on as in English.
        if (const uint32_t dvar = PPC_LOAD_U32(T_DATA_SafeAreaLanguageDvar))
            if (PPC_LOAD_U32(dvar + T_DVAR_INT_VALUE) == T_SAFE_AREA_LANGUAGE_KEPT) return false;
#endif
        return true;
    }
}

GUEST_HOOK(T_Menus_Open)
{
    const uint32_t context = ctx.T_MENUS_OPEN_CONTEXT.u32;
    const uint32_t menu = ctx.T_MENUS_OPEN_MENU.u32;
    if (SameName(MenuName(base, menu), T_SAFE_AREA_MENU) && PassOver(base))
    {
        if (const uint32_t instead = FindMenu(base, context, T_SAFE_AREA_NEXT))
        {
            LOGI("menus: %s passed over with the whole screen; %s instead", T_SAFE_AREA_MENU, T_SAFE_AREA_NEXT);
            console::RunNow(T_SAFE_AREA_WHOLE_SCREEN);
            ctx.T_MENUS_OPEN_MENU.u64 = instead;
        }
        else
            LOGW("menus: %s is not loaded; %s shown as the console does", T_SAFE_AREA_NEXT, T_SAFE_AREA_MENU);
    }
    GUEST_ORIG(T_Menus_Open)(ctx, base);
}

#endif
