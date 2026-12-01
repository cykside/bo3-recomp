// The gate the game's threads stop at while the app is in the background
// (runtime/pause_gate.h): an open gate never holds anybody, a closed one holds
// every thread that reaches it until it opens or the run ends, and an opening
// that comes while a thread is on its way in is never missed.
#include "pause_gate.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <atomic>
#include <cassert>
#include <chrono>
#include <thread>
#include <vector>

namespace
{
    // Until `count` threads are held, or a second has passed.
    bool HeldWithin(const PauseGate& gate, unsigned count)
    {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(1);
        while (gate.Waiting() < count)
        {
            if (std::chrono::steady_clock::now() > deadline) return false;
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        return true;
    }
}

int main()
{
    // Open: nobody waits, and nobody is told they waited.
    {
        PauseGate gate;
        assert(!gate.Closed());
        assert(!gate.Wait());
        gate.Close();
        gate.Open();
        assert(!gate.Wait());
    }

    // Closed: two threads (the frame loop and the mixer) are held until it opens.
    {
        PauseGate gate;
        gate.Close();
        assert(gate.Closed());
        std::atomic<int> through{ 0 }, waited{ 0 };
        std::vector<std::thread> threads;
        for (int i = 0; i < 2; i++)
            threads.emplace_back([&] {
                if (gate.Wait()) waited++;
                through++;
            });
        assert(HeldWithin(gate, 2));
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        assert(through == 0);
        gate.Open();
        for (auto& thread : threads) thread.join();
        assert(through == 2 && waited == 2);
        assert(gate.Waiting() == 0);
    }

    // The run ending lets a held thread go, and the gate holds nobody after it.
    {
        PauseGate gate;
        gate.Close();
        std::atomic<bool> through{ false };
        std::thread waiter([&] {
            gate.Wait();
            through = true;
        });
        assert(HeldWithin(gate, 1));
        assert(!through);
        gate.Release();
        waiter.join();
        assert(through);
        assert(gate.Closed());
        assert(!gate.Wait());
    }

    // Closed and opened again while a thread is on its way in, many times
    // over: every thread comes out (a missed opening would hang here, and the
    // test's timeout says so).
    {
        PauseGate gate;
        for (int round = 0; round < 2000; round++)
        {
            gate.Close();
            std::thread waiter([&] { gate.Wait(); });
            if (round % 2) std::this_thread::yield();
            gate.Open();
            waiter.join();
        }
        assert(gate.Waiting() == 0);
    }
    return 0;
}
