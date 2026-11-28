// Which game type Advanced Warfare's multiplayer loads the scripts of, and
// whether the port's Exo Zombies bots' script is loaded beside them
// (runtime/aw_game_type.h). C0022: loaded in the virtual lobby, the script's
// calls into the zombies' scripts ended the level with "unknown function".
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "runtime/aw_game_type.h"
#include "runtime/aw_zombie_bots.h"

#include <cassert>
#include <cstdio>

using namespace awgametype;

int main()
{
    // ---- the game type the title loads ------------------------------------
    // The virtual lobby is loaded under either of its flags, whatever
    // g_gametype holds: after Exo Zombies it can still say zombies.
    assert(Loading(true, false, "zombies") == "vlobby");
    assert(Loading(false, true, "war") == "vlobby");
    assert(Loading(true, true, "") == "vlobby");
    assert(Loading(false, false, "zombies") == "zombies");
    assert(Loading(false, false, "war") == "war");
    assert(Loading(false, false, "") == "");

    // ---- the bots' script: Exo Zombies' matches alone ----------------------
    const std::string_view bots = awzombiebots::kGameType;
    assert(Runs(bots, Loading(false, false, "zombies")));
    assert(!Runs(bots, Loading(true, false, "zombies")));    // the lobby behind the menus (C0022)
    assert(!Runs(bots, Loading(false, true, "zombies")));
    assert(!Runs(bots, Loading(false, false, "war")));       // a multiplayer match
    assert(!Runs(bots, Loading(false, false, "horde")));     // Exo Survival
    assert(!Runs(bots, Loading(false, false, "")));          // no dvar yet
    assert(!Runs(bots, "zombies_extra"));                    // a whole name, not its start

    // ---- a player's own mod: every game type ------------------------------
    assert(Runs("", "vlobby"));
    assert(Runs("", "war"));
    assert(Runs("", ""));

    std::puts("aw_game_type_test: ok");
    return 0;
}
