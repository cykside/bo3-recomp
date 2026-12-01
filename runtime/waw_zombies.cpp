// World at War's Nazi Zombies from the launcher (MW2_CONTENT_LEVEL, as the
// launcher names a map pack's level for Modern Warfare 3).
//
// The disc's menus offer Nacht der Untoten at the end of Mission Select, and
// only once the campaign is finished: the list shows the missions up to the
// profile's mis_01, and the zombies' entry from mis_01_unlock (15) on. The
// entry itself does `devmap nazi_zombie_prototype`, and so does this, once
// the title has started: the cue is the last command its start-up queues,
// `splitscreencontrols`, after the common and the menus' fastfiles are loaded
// and the profile is read (MW2_TRACE_CBUF shows the order). The profile's
// progress is left as it is.
//
// Black Ops' Kino der Toten from the launcher (MW2_CONTENT_LEVEL, as the launcher
// names a map pack's level for Modern Warfare 3): a level of the campaign's
// executable, started by `devmap zombie_theater` at this title's cue (kCue below).
#include <ppc_recomp_shared.h>
#include "title.h"
#include "console.h"
#include "diagnostics.h"
#include "env.h"
#include "log.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <string>

#if (defined(WAW_TITLE) && !defined(WAW_TITLE_MP)) || (defined(BO1_TITLE) && !defined(BO1_TITLE_MP))

namespace
{
#if defined(BO1_TITLE)
    // The main menu's own opening, the first command after the start-up's
    // configuration files and movies.
    constexpr char kCue[] = "cmd mlvl open main";
#else
    constexpr char kCue[] = "splitscreencontrols";
#endif

    // The level the launcher asked for, or nothing: a name of the title's own
    // kind only, since it goes into a console line.
    const std::string& Wanted()
    {
        static const std::string level = [] {
            const char* text = env::Text("MW2_CONTENT_LEVEL");
            std::string name = text ? text : "";
            const bool plain = std::all_of(name.begin(), name.end(), [](char c) { return std::isalnum(uint8_t(c)) || c == '_'; });
            if (!name.empty() && !plain) {
                LOGW("zombies: MW2_CONTENT_LEVEL names \"%s\", which is no level's name; the game starts at its menu", text);
                name.clear();
            }
            return name;
        }();
        return level;
    }
}

// Cbuf_AddText(localClientNum, text).
GUEST_HOOK(T_Cbuf_AddText)
{
    if (ctx.r4.u32) {
        const char* text = reinterpret_cast<const char*>(base + ctx.r4.u32);
        static const bool traced = diag::Flag("MW2_TRACE_CBUF");
        if (traced) LOGI("cbuf(%u): %s", ctx.r3.u32, text);
        static bool started = false;
        if (!started && !Wanted().empty() && !std::strncmp(text, kCue, sizeof kCue - 1)) {
            started = true;
            LOGI("zombies: the title has started; MW2_CONTENT_LEVEL: %s is loaded", Wanted().c_str());
            console::RunNow(("devmap " + Wanted()).c_str());
        }
    }
    GUEST_ORIG(T_Cbuf_AddText)(ctx, base);
}

#endif
