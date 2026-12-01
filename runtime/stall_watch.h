#pragma once
// What the stall watchdog (stutters.cpp) counts as a stall: no world frame
// for a threshold, in time the run was not held by the app's pause
// (runtime/pause_gate.h). A game left in the background stops on purpose --
// its frame loop waits at the gate -- and a watchdog that read that as a hang
// dumped every thread's stack into the log (Modern Warfare 3 on the Thor,
// bg-pause's phone check). Kept apart from the diagnostics so it can be
// tested on its own (tests/stall_watch_test.cpp); times are microseconds on
// one clock the caller chooses (pacing::Microseconds).

#include <algorithm>
#include <atomic>
#include <cstdint>

class StallWatch
{
public:
    explicit StallWatch(int64_t thresholdUs) : thresholdUs_(thresholdUs) {}

    // The app went to the background (`paused`) or came back, `nowUs`. Both
    // restart the timing: a frame that was due before the pause is not late
    // for the time the run was held, and one due at the resume is due from
    // then. Any thread; the app's main thread calls it.
    void Away(bool paused, int64_t nowUs)
    {
        restartedUs_.store(nowUs, std::memory_order_relaxed);
        // After the restart, so a reader that sees the run going again sees
        // the restart too.
        paused_.store(paused, std::memory_order_release);
    }

    bool Paused() const { return paused_.load(std::memory_order_acquire); }

    // Time since the last world frame at `nowUs`, not counting what was
    // before the last pause or resume. For a gap between two frames (a frame
    // that comes after a pause is not a long one).
    int64_t SinceUs(int64_t nowUs, int64_t lastWorldUs) const
    {
        return nowUs - std::max(lastWorldUs, restartedUs_.load(std::memory_order_relaxed));
    }

    // True once for each stall: no world frame for the threshold while the
    // run was not held. The stall is the frame it is waiting for
    // (`lastWorldUs`), so one that goes on is one report. One thread asks
    // (the watcher).
    bool Stalled(int64_t nowUs, int64_t lastWorldUs)
    {
        if (paused_.load(std::memory_order_acquire)) return false;
        if (lastWorldUs == reported_ || SinceUs(nowUs, lastWorldUs) < thresholdUs_) return false;
        reported_ = lastWorldUs;
        return true;
    }

private:
    const int64_t thresholdUs_;
    std::atomic<bool> paused_{ false };
    std::atomic<int64_t> restartedUs_{ INT64_MIN };
    int64_t reported_ = -1;
};
