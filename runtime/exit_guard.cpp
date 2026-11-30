#include "exit_guard.h"

#include <cstdio>
#include <cstdlib>
#include <mutex>

namespace
{
    // Written once, under the once_flag, before the first registration;
    // atexit's own lock orders that before the handler reads them.
    void (*g_report)() = nullptr;
    int g_status = 0;

    void EndWithoutDestructors()
    {
        if (g_report) g_report();
        std::fflush(nullptr);
        std::_Exit(g_status);
    }
}

void exit_guard::Arm(void (*report)(), int status)
{
    static std::once_flag once;
    std::call_once(once, [&] {
        g_report = report;
        g_status = status;
    });
    std::atexit(EndWithoutDestructors);
}
