#pragma once
// Where the game's threads stop while the app is not in front (Android:
// runtime/android/window.cpp). The title's frame loop waits here once a frame
// (VdSwap) and the audio mixer once a mixer frame, so a game left in the
// background uses no processor: everything else the title runs waits on
// those two. Kept apart from the Android layer so it can be tested on its own
// (tests/pause_gate_test.cpp).
//
// Closing it is not waiting for anybody: the app's main thread closes it in
// onPause and returns at once, and the threads stop the next time they reach
// it. Opening it, or ending the run, lets every waiter go. The state changes
// under the same lock the waiters check it under, so an opening is never
// missed by a thread that was about to wait.

#include <atomic>
#include <condition_variable>
#include <mutex>

class PauseGate
{
public:
    void Close() { Set(true); }
    void Open() { Set(false); }

    // The run is ending: nothing waits here from now on, closed or not.
    void Release()
    {
        {
            std::lock_guard lock(lock_);
            released_ = true;
        }
        wake_.notify_all();
    }

    bool Closed() const { return closed_.load(std::memory_order_relaxed); }

    // Blocks while the gate is closed and the run goes on. True when it
    // waited, which is what a caller that keeps its own clock wants to know.
    bool Wait()
    {
        if (!closed_.load(std::memory_order_acquire)) return false;
        std::unique_lock lock(lock_);
        if (released_ || !closed_.load(std::memory_order_relaxed)) return false;
        waiting_++;
        wake_.wait(lock, [this] { return released_ || !closed_.load(std::memory_order_relaxed); });
        waiting_--;
        return true;
    }

    // Threads stopped here right now.
    unsigned Waiting() const
    {
        std::lock_guard lock(lock_);
        return waiting_;
    }

private:
    void Set(bool closed)
    {
        {
            std::lock_guard lock(lock_);
            closed_.store(closed, std::memory_order_release);
        }
        wake_.notify_all();
    }

    mutable std::mutex lock_;
    std::condition_variable wake_;
    std::atomic<bool> closed_{ false };
    bool released_ = false;
    unsigned waiting_ = 0;
};
