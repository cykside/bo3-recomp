// The program a title's menu starts when it asks the loader for its other
// executable (runtime/install/next_title.h). Black Ops III's main menu asks
// for default_zm.xex: a name with no program ended the run and started
// nothing, which closed the app at "Zombies".
#include "runtime/install/next_title.h"

#include <cassert>
#include <string_view>

using install::ProgramFor;

int main()
{
    for (const bool blackOps3 : { false, true })
    {
        // Both of a title's executables have a program, and they differ.
        const char* first = ProgramFor("default.xex", blackOps3);
        const char* second = ProgramFor(install::SecondExecutable(blackOps3), blackOps3);
        assert(first && second && std::string_view(first) != second);
        assert(std::string_view(first).starts_with("mw2-sp") && std::string_view(second).starts_with("mw2-mp"));
        // Nothing else has one: the names are compared whole.
        for (const char* other : { "", "default", "default.xexp", "default_sp.xex", "dash.xex", "DEFAULT.XEX" })
            assert(!ProgramFor(other, blackOps3));
    }
    // Each title's second executable is its own alone.
    assert(ProgramFor("default_zm.xex", true) && !ProgramFor("default_zm.xex", false));
    assert(ProgramFor("default_mp.xex", false) && !ProgramFor("default_mp.xex", true));
    return 0;
}
