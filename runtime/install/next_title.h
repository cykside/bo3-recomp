#pragma once
// The program of each of a title's two executables, beside the one running:
// what XamLoaderLaunchTitle's name on the disc is turned into (install.cpp,
// StartNextTitle; the Android app has the same two in Title.kt).
#include <string_view>

namespace install
{
    // The disc's name of a title's second executable. Black Ops III's is the
    // zombies', which its main menu starts by name as the other titles'
    // campaigns start their multiplayer.
    constexpr std::string_view SecondExecutable(bool blackOps3)
    {
        return blackOps3 ? "default_zm.xex" : "default_mp.xex";
    }

    // Null for a name that is neither of the title's executables.
    constexpr const char* ProgramFor(std::string_view xex, bool blackOps3)
    {
#ifdef _WIN32
        if (xex == "default.xex") return "mw2-sp.exe";
        if (xex == SecondExecutable(blackOps3)) return "mw2-mp.exe";
#else
        if (xex == "default.xex") return "mw2-sp";
        if (xex == SecondExecutable(blackOps3)) return "mw2-mp";
#endif
        return nullptr;
    }
}
