#include "dirty_disc.h"
#include "../log.h"

#include <mutex>

namespace
{
    std::mutex g_lock;
    std::string g_cutOff;       // the first file the title asked for that the image was cut short of
    std::string g_absent;       // the last fastfile the title asked for that is nowhere
    bool g_said = false;        // the log has the line
}

void kernel::dirtydisc::TitleAsked()
{
    std::lock_guard g(g_lock);
    g_said = true;
    LOGE("the title reported a dirty disc and asked for the error UI");
}

void kernel::dirtydisc::NoteCutOff(const std::string& name)
{
    std::lock_guard g(g_lock);
    if (!g_cutOff.empty()) return;
    g_cutOff = name;
    LOGW("disc: the title asked for %s, which the disc image names but is cut short of", name.c_str());
}

bool kernel::dirtydisc::OnRestart(bool leftError)
{
    std::lock_guard g(g_lock);
    if (!leftError || g_cutOff.empty() || g_said) return false;
    g_said = true;
    LOGE("the title reported a dirty disc: it ended on an error after asking for %s, which the disc image names "
         "but is cut short of", g_cutOff.c_str());
    return true;
}

void kernel::dirtydisc::NoteAbsent(const std::string& name)
{
    if (name.size() < 3 || name.compare(name.size() - 3, 3, ".ff") != 0) return;
    std::lock_guard g(g_lock);
    g_absent = name;
}

bool kernel::dirtydisc::OnSameErrorAgain(const std::string& startedWith, const std::string& left, double seconds)
{
    // A run a player was in for minutes ended on its own account.
    constexpr double kSoon = 180;
    std::lock_guard g(g_lock);
    // The same text, or the same with the title's one-letter mark before it:
    // a campaign started after "eTEXT" leaves "TEXT" behind a zero and the
    // run after that "eTEXT" again (seen on a phone: 84 starts).
    const auto same = [](const std::string& a, const std::string& b) { return a == b || a == "e" + b; };
    if (left.empty() || startedWith.empty() || !(same(left, startedWith) || same(startedWith, left)) ||
        seconds > kSoon || g_said) return false;
    g_said = true;
    LOGE("the title reported a dirty disc: started after the error \"%s\", it ended on the same error %.0f s later; "
         "the last fastfile it asked for that is not among the game's files: %s",
         left.c_str(), seconds, g_absent.empty() ? "none" : g_absent.c_str());
    return true;
}

void kernel::dirtydisc::Reset()
{
    std::lock_guard g(g_lock);
    g_cutOff.clear();
    g_absent.clear();
    g_said = false;
}
