#pragma once
// MW2_UNLOCK_ALL, the one switch of every title's "everything unlocked"
// (docs/unlocks.md): on unless it is set to "0". Unset and empty are on, so a
// player who never opened the settings has it, and the app writes "1" or "0".
// MW2_TRACE_UNLOCKS=1 (diagnostics builds) logs what a title asks and what it
// would have answered, each question once: how a menu that still shows a
// padlock is traced to the check behind it.
#include "diagnostics.h"
#include "env.h"

#include <mutex>
#include <string>
#include <unordered_set>

namespace unlock
{
    inline bool Enabled()
    {
        static const bool on = [] {
            const char* value = env::Text("MW2_UNLOCK_ALL");
            return !(value && value[0] == '0' && value[1] == 0);
        }();
        return on;
    }

    inline bool Trace()
    {
        static const bool on = diag::Flag("MW2_TRACE_UNLOCKS");
        return on;
    }

    // Whether a traced question is asked for the first time. The menus ask on
    // one thread and the script on the server's.
    inline bool FirstTime(const std::string& question)
    {
        static std::mutex lock;
        static std::unordered_set<std::string> asked;
        const std::lock_guard<std::mutex> hold(lock);
        return asked.insert(question).second;
    }
}
