// SaidOnce (runtime/said_once.h): a warning a draw brings on every frame is
// written once per thing it is about. The first ask about a key answers yes and
// every later one no, a different key is a first of its own, and past the cap
// nothing new is said, a key already said included. Many threads asking about
// the same key get one yes between them.
//
// It asserts rather than reporting, so ctest passes or fails.
#include "said_once.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

namespace
{
    int g_failures = 0;

    void Check(bool ok, const std::string& what)
    {
        if (ok) return;
        g_failures++;
        std::printf("FAILED: %s\n", what.c_str());
    }
}

int main()
{
    {
        SaidOnce<uint64_t> said(8);
        Check(said.First(0xC3EC059677E88AC6ull), "the first ask about a pipeline is said");
        int again = 0;
        for (int frame = 0; frame < 1000; frame++)
            again += said.First(0xC3EC059677E88AC6ull);
        Check(again == 0, "the same pipeline asked for on a thousand frames is not said again");
        Check(said.First(0xD83E000000000001ull), "another pipeline is said");
        Check(!said.First(0xD83E000000000001ull), "and said once");
    }
    {
        SaidOnce<uint64_t> said(3);
        int first = 0;
        for (uint64_t key = 0; key < 10; key++)
            first += said.First(key);
        Check(first == 3, "past the cap nothing new is said (" + std::to_string(first) + " of 10)");
        Check(!said.First(0), "a key said before the cap was reached stays said");
        Check(!said.First(9), "a key past the cap is not said later either");
    }
    {
        SaidOnce<uint64_t> said(64);
        std::atomic<int> first{ 0 };
        std::vector<std::thread> threads;
        for (int t = 0; t < 8; t++)
            threads.emplace_back([&] {
                for (int i = 0; i < 1000; i++)
                    first += said.First(42);
            });
        for (std::thread& thread : threads) thread.join();
        Check(first == 1, "eight threads asking about one key get one yes (" + std::to_string(first.load()) + ")");
    }

    if (g_failures)
    {
        std::printf("%d check(s) failed\n", g_failures);
        return 1;
    }
    std::printf("said-once: all checks passed\n");
    return 0;
}
