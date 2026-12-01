// World at War's job workers wait where they have nothing to take.
//
// The console gives each worker a hardware thread, and the title's worker
// loop never waits: a lap clears the workers' event and looks into every
// queue, again and again (T_Job_WorkerLap in runtime/title.h). On a phone the
// title's threads outnumber the fast cores, and two workers going round empty
// queues held cores the main thread, the back end and the ring consumer stood
// ready for: in Semper Fi's village on an AYN Thor two thirds of a worker's
// processor time was NtClearEvent, its jobs a quarter.
//
// A worker that has found nothing for T_JOB_IDLE_WAIT_US waits here until
// T_Job_Add has counted an entry in, or a millisecond has passed: the title
// adds entries nowhere else, and the millisecond is for what this cannot see.
// A worker does not wait while a queue still counts an entry (one that its
// own check refused for now), and the threads that help with jobs while they
// wait for one (sub_8242CCA8) are left as they are.
#include <ppc_recomp_shared.h>
#include "title.h"
#include "env.h"
#include "guest.h"
#include "log.h"
#include "kernel/objects.h"

#ifdef T_Job_WorkerLap
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>

namespace
{
    using Clock = std::chrono::steady_clock;

    std::atomic<uint32_t> g_added{ 0 };     // entries counted in, ever
    std::atomic<uint32_t> g_waiting{ 0 };   // workers in the wait below
    std::mutex g_lock;
    std::condition_variable g_wake;

    // A lap that took longer than this did a job (or lost its core).
    constexpr auto kEmptyLap = std::chrono::microseconds(5);

    std::chrono::microseconds IdleBeforeWait()
    {
        static const auto idle = [] {
            const auto us = env::Number("MW2_JOB_IDLE_WAIT_US", T_JOB_IDLE_WAIT_US);
            if (us) LOGI("jobs: a worker with nothing to take for %llu us waits for an entry", (unsigned long long)us);
            return std::chrono::microseconds(us);
        }();
        return idle;
    }

    bool AnyQueued()
    {
        for (uint32_t i = 0; i < T_JOB_QUEUE_COUNT; i++)
            if (int32_t(uint32_t(*GuestPtr<be32>(T_JOB_QUEUES + i * T_JOB_QUEUE_BYTES + T_JOB_QUEUE_READY))) > 0)
                return true;
        return false;
    }
}

GUEST_HOOK(T_Job_Add)
{
    GUEST_ORIG(T_Job_Add)(ctx, base);
    // Counted before the waiters are: a worker counts itself in before it
    // reads this, so one of the two sees the other.
    g_added.fetch_add(1);
    if (g_waiting.load())
    {
        { std::lock_guard held(g_lock); }
        g_wake.notify_all();
    }
}

GUEST_HOOK(T_Job_WorkerLap)
{
    const auto idle = IdleBeforeWait();
    if (idle.count() == 0)
    {
        GUEST_ORIG(T_Job_WorkerLap)(ctx, base);
        return;
    }
    thread_local Clock::time_point lastJob = Clock::now();
    const uint32_t added = g_added.load();
    const auto began = Clock::now();
    GUEST_ORIG(T_Job_WorkerLap)(ctx, base);
    const auto ended = Clock::now();
    if (ended - began > kEmptyLap) { lastJob = ended; return; }
    if (ended - lastJob < idle || AnyQueued()) return;

    {
        std::unique_lock held(g_lock);
        g_waiting.fetch_add(1);
        // Once: whatever ends the wait, the next lap looks for itself.
        if (g_added.load() == added) g_wake.wait_for(held, std::chrono::milliseconds(1));
        g_waiting.fetch_sub(1);
    }
    // Woken for an entry: more are likely, so the idle time starts again.
    if (g_added.load() != added) lastJob = Clock::now();
    // Nothing came, and the app is not in front: a thousand laps a second
    // of nothing until it is back (kernel::HoldWhileAway).
    else kernel::HoldWhileAway();
}
#endif
