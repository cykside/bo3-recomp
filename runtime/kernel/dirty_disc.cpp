#include "dirty_disc.h"
#include "../log.h"

#include <mutex>

namespace
{
    std::mutex g_lock;
    std::string g_cutOff;       // the first file the title asked for that the image was cut short of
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

void kernel::dirtydisc::Reset()
{
    std::lock_guard g(g_lock);
    g_cutOff.clear();
    g_said = false;
}
