// Bots for Black Ops' multiplayer: MW2_BOTS=<n> starts a match against the
// title's own bots, with the switches bots.cpp and aw_bots.cpp take.
//
// The executable has the whole of Combat Training: the test clients, their
// think and names, and the scripts, which add `bot_friends` and `bot_enemies`
// bots of `bot_difficulty` to a match whose `xblive_basictraining` is set.
// The menus reach it through Xbox LIVE only. A match from Local's Split
// Screen has none whatever the dvars say, and System Link's screen lists
// matches and hosts none, so the match is started here, as the console would
// start it: the dvars, `systemlink 1`, the first controller's client made the
// active one (`makeLocalClientActive`: without it `map` ends in
// XBOXLIVE_MUSTLOGIN, sub_82255C10) and `map`. The cue is the last line the
// start-up queues (MW2_TRACE_CBUF shows them); the lines wait for the first
// frame's pump of the console. The map is the launcher's
// (MW2_CONTENT_LEVEL) or Nuketown.
#include <ppc_recomp_shared.h>
#include "title.h"
#include "bots.h"
#include "console.h"
#include "diagnostics.h"
#include "env.h"
#include "log.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <strings.h>

#if defined(BO1_TITLE_MP) && defined(T_Cbuf_AddText)

namespace
{
    // The last of the start-up's configuration files.
    constexpr char kCue[] = "exec default_720p.cfg";
    // A server has eighteen slots; Combat Training plays six a side.
    constexpr int kMostBots = 11;
    constexpr const char* kSkills[4] = { "Recruit", "Regular", "Hardened", "Veteran" };

    struct Settings
    {
        int count, skill;
        bool against;           // every bot on the side the host is not on
        std::string level;

        Settings()
        {
            count = int(std::min<uint64_t>(env::Number("MW2_BOTS"), kMostBots));
            skill = int(std::min<uint64_t>(env::Number("MW2_BOT_SKILL", 1), 3));
            const char* teams = env::Text("MW2_BOT_TEAMS");
            against = teams && (!strcasecmp(teams, "against") || !strcmp(teams, "1"));
            // A name of the title's own kind only: it goes into a console line.
            const char* text = env::Text("MW2_CONTENT_LEVEL");
            level = text ? text : "";
            if (level.empty() || !std::all_of(level.begin(), level.end(),
                                              [](char c) { return std::isalnum(uint8_t(c)) || c == '_'; }))
                level = "mp_nuked";
            if (count > 0)
                LOGI("bots: MW2_BOTS: a match on %s with %d of the title's bots, %s, %s", level.c_str(), count,
                     kSkills[skill], against ? "against the host's team" : "filling both teams");
        }
    };
    Settings& Wanted()
    {
        static Settings settings;
        return settings;
    }

    // The host is one of the friendly side, so with both teams filled the
    // smaller half of the bots joins him.
    void Dvars()
    {
        const Settings& wanted = Wanted();
        const int friendly = wanted.against ? 0 : wanted.count / 2;
        console::RunNow("set xblive_basictraining 1");
        console::RunNow(("set bot_friends " + std::to_string(friendly)).c_str());
        console::RunNow(("set bot_enemies " + std::to_string(wanted.count - friendly)).c_str());
        console::RunNow(("set bot_difficulty " + std::to_string(wanted.skill)).c_str());
    }
}

// `bots <n>`, `bots +`, `bots -`, `bots skill <0-3>`: the scripts read the
// dvars as a match starts, so the line takes effect at the next one
// (`map_restart`).
bool bots::ConsoleLine(const char* text)
{
    while (*text == ' ' || *text == '\t') ++text;
    if (strncasecmp(text, "bots", 4) != 0) return false;
    const char* rest = text + 4;
    if (*rest && *rest != ' ' && *rest != '\t' && *rest != '\n' && *rest != '\r') return false;
    while (*rest == ' ' || *rest == '\t') ++rest;

    Settings& settings = Wanted();
    if (!strncasecmp(rest, "skill", 5)) settings.skill = std::clamp(int(std::strtol(rest + 5, nullptr, 10)), 0, 3);
    else if (*rest == '+') settings.count = std::min(settings.count + 1, kMostBots);
    else if (*rest == '-') settings.count = std::max(settings.count - 1, 0);
    else if (*rest >= '0' && *rest <= '9') settings.count = std::clamp(int(std::strtol(rest, nullptr, 10)), 0, kMostBots);
    LOGI("bots: %d wanted, %s, from the next match on", settings.count, kSkills[settings.skill]);
    Dvars();
    return true;
}

// Cbuf_AddText(localClientNum, text).
GUEST_HOOK(T_Cbuf_AddText)
{
    if (ctx.r4.u32) {
        const char* text = reinterpret_cast<const char*>(base + ctx.r4.u32);
        static const bool traced = diag::Flag("MW2_TRACE_CBUF");
        if (traced) LOGI("cbuf(%u): %s", ctx.r3.u32, text);
        if (bots::ConsoleLine(text)) return;
        static bool started = false;
        if (!started && Wanted().count > 0 && std::strstr(text, kCue)) {
            started = true;
            LOGI("bots: the title has started; the match on %s is loaded", Wanted().level.c_str());
            Dvars();
            console::RunNow("set systemlink 1");
            console::RunNow("makeLocalClientActive");
            console::RunNow(("map " + Wanted().level).c_str());
        }
    }
    GUEST_ORIG(T_Cbuf_AddText)(ctx, base);
}

#endif
