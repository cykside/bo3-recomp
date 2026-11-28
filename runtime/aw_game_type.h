#pragma once
// Which game type's scripts Advanced Warfare's multiplayer (title update 17)
// is loading, and whether a script of the port's own for one game type is
// loaded beside them (mods.cpp, aw_zombie_bots.cpp).
//
// A script is linked as it loads: a call into another script that the game
// type does not load ends the level with the game's "unknown function"
// (C0022: the Exo Zombies bots' script calls maps\mp\zombies\_util, so loaded
// in the virtual lobby behind the multiplayer's menus it stopped the way into
// Local Play's lobby; the title starts again and shows the error).
#include <string_view>

namespace awgametype
{
    // What GScr_LoadGameTypeScript (title.h) loads maps/mp/gametypes/<this>
    // for: the virtual lobby's, while either of its two flags is set, whatever
    // g_gametype says; g_gametype's string otherwise.
    inline std::string_view Loading(bool lobby, bool lobbyToo, std::string_view gametype)
    {
        return lobby || lobbyToo ? std::string_view("vlobby") : gametype;
    }

    // Whether a script meant for `wanted` (empty: every game type) is loaded
    // while the title loads `loading`'s.
    inline bool Runs(std::string_view wanted, std::string_view loading)
    {
        return wanted.empty() || wanted == loading;
    }
}
