// A fault inside a stack walk ends the walk, not the process
// (runtime/unwind_guard.h). Case C0062: on a Snapdragon SM8845, whose
// processor traps a failed pointer authentication (FEAT_FPAC), the unwinder
// writing a thread's stack from the stall watch's SIGUSR1 took SIGILL at its
// autia1716, and the fault handler's own walk took it again: MW3 died as a
// level loaded. Here the walks fault on purpose, with an undefined
// instruction and a write to a page that has no access, in the handlers the
// runtime uses (crash.cpp).
#include "unwind_guard.h"

#include <unwind.h>

#include <atomic>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <pthread.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>

namespace
{
    int g_failures = 0;

    void Check(bool ok, const std::string& what)
    {
        if (ok) return;
        g_failures++;
        std::printf("FAILED: %s\n", what.c_str());
    }

    constexpr size_t kPage = 4096;
    char* g_page = nullptr;   // no access while a walk is to fault on it

    std::atomic<int> g_left{ 0 };
    std::atomic<int> g_notOurs{ 0 };

    // crash.cpp's FaultHandler, as far as the guard goes: inside a walk the
    // walk ends; anywhere else the fault is the handler's (here: the page is
    // made writable and the write runs again, so the test can go on).
    void Fault(int sig, siginfo_t*, void*)
    {
        if (sig == SIGILL || sig == SIGSEGV || sig == SIGBUS)
        {
            // Counted before Leave, which does not return inside a walk;
            // taken back when it does, outside one.
            g_left++;
            unwind_guard::Leave();
            g_left--;
        }
        g_notOurs++;
        mprotect(g_page, kPage, PROT_READ | PROT_WRITE);
    }

    [[gnu::noinline]] void UndefinedInstruction()
    {
#if defined(__x86_64__) || defined(__i386__)
        asm volatile("ud2");
#elif defined(__aarch64__)
        asm volatile(".inst 0x00000000");   // udf #0
#else
#error "an undefined instruction for this processor"
#endif
    }

    [[gnu::noinline]] void WriteToTheClosedPage()
    {
        *static_cast<volatile char*>(g_page) = 1;
    }

    // A walk: takes [before] frames, faults, and would take more.
    struct Walk
    {
        volatile int taken = 0;
        void (*fault)() = nullptr;
        int before = 0;
        void operator()()
        {
            for (int i = 0; i < before; i++) taken = taken + 1;
            if (fault) fault();
            taken = taken + 100;
        }
    };

    void Install(int sig, void (*handler)(int, siginfo_t*, void*))
    {
        struct sigaction action {};
        action.sa_sigaction = handler;
        action.sa_flags = SA_SIGINFO;
        sigemptyset(&action.sa_mask);
        sigaction(sig, &action, nullptr);
    }

    bool Blocked(int sig)
    {
        sigset_t now;
        pthread_sigmask(SIG_BLOCK, nullptr, &now);
        return sigismember(&now, sig) == 1;
    }

    void AWalkThatFaultsEndsWhereItFaulted()
    {
        g_left = 0;
        Walk walk;
        walk.fault = &UndefinedInstruction;
        walk.before = 3;
        const bool whole = unwind_guard::Run(walk);
        Check(!whole, "a walk that took SIGILL is reported as ended by a fault");
        Check(walk.taken == 3, "the frames taken before the fault are kept (" + std::to_string(walk.taken) + ")");
        Check(g_left == 1, "the fault handler left the walk");
        Check(!Blocked(SIGILL), "SIGILL is not left blocked after the walk");

        // C0062's second fault: the next walk faults the same way, and is
        // ended the same way, instead of the kernel's taking a blocked SIGILL
        // as the end of the process.
        g_left = 0;
        Walk again;
        again.fault = &UndefinedInstruction;
        Check(!unwind_guard::Run(again), "a second faulting walk is ended too");
        Check(g_left == 1, "the second fault was left the same way");

        mprotect(g_page, kPage, PROT_NONE);
        g_left = 0;
        Walk segv;
        segv.fault = &WriteToTheClosedPage;
        segv.before = 2;
        Check(!unwind_guard::Run(segv), "a walk that took SIGSEGV is ended");
        Check(segv.taken == 2, "the frames before the SIGSEGV are kept");
        Check(!Blocked(SIGSEGV), "SIGSEGV is not left blocked after the walk");
        mprotect(g_page, kPage, PROT_READ | PROT_WRITE);

        Walk fine;
        fine.before = 5;
        Check(unwind_guard::Run(fine), "a walk that does not fault returns whole");
        Check(fine.taken == 105, "a whole walk ran to its end");
    }

    void AFaultOutsideAWalkIsTheHandlers()
    {
        g_notOurs = 0;
        g_left = 0;
        mprotect(g_page, kPage, PROT_NONE);
        WriteToTheClosedPage();   // the handler opens the page and the write runs again
        Check(g_notOurs == 1, "a fault outside any walk reaches the rest of the handler");
        Check(g_left == 0, "Leave did not claim a fault outside a walk");
        Check(g_page[0] == 1, "the write went through once the handler opened the page");

        // Nor one after a walk has ended, by a fault or not.
        Walk faulting;
        faulting.fault = &UndefinedInstruction;
        unwind_guard::Run(faulting);
        Walk fine;
        unwind_guard::Run(fine);
        g_notOurs = 0;
        mprotect(g_page, kPage, PROT_NONE);
        WriteToTheClosedPage();
        Check(g_notOurs == 1, "a fault after the walks is the handler's again");
    }

    void AFaultInAnInnerWalkEndsThatOneOnly()
    {
        g_left = 0;
        Walk inner;
        inner.fault = &UndefinedInstruction;
        bool innerWhole = true;
        int outerAfter = 0;
        const bool outerWhole = unwind_guard::Run([&] {
            innerWhole = unwind_guard::Run(inner);
            outerAfter = 1;
        });
        Check(!innerWhole, "the inner walk was ended by its fault");
        Check(outerWhole && outerAfter == 1, "the outer walk went on to its end");
        Check(g_left == 1, "one fault, left once");

        // The outer walk's own fault, after the inner one, ends the outer one.
        Walk faulting;
        faulting.fault = &UndefinedInstruction;
        int reached = 0;
        const bool outer = unwind_guard::Run([&] {
            Walk fine;
            unwind_guard::Run(fine);
            UndefinedInstruction();
            reached = 1;
        });
        Check(!outer && reached == 0, "a fault after an inner walk ends the outer walk");
    }

    // crash.cpp's ThreadDumpHandler: a thread's stack written from SIGUSR1,
    // sent by another thread, as the stall watch does.
    std::atomic<int> g_dumps{ 0 };
    std::atomic<bool> g_dumpWhole{ true };
    std::atomic<bool> g_stop{ false };
    std::atomic<long> g_spins{ 0 };

    void Dump(int)
    {
        Walk walk;
        walk.fault = &UndefinedInstruction;
        g_dumpWhole = unwind_guard::Run(walk);
        g_dumps++;
    }

    void* Working(void*)
    {
        while (!g_stop.load()) g_spins++;
        return nullptr;
    }

    void AThreadsDumpFromSigusr1Survives()
    {
        struct sigaction dump {};
        dump.sa_handler = Dump;
        dump.sa_flags = SA_RESTART;
        sigemptyset(&dump.sa_mask);
        sigaction(SIGUSR1, &dump, nullptr);

        pthread_t worker;
        pthread_create(&worker, nullptr, Working, nullptr);
        for (int round = 1; round <= 3; round++)
        {
            pthread_kill(worker, SIGUSR1);
            for (int i = 0; i < 2000 && g_dumps.load() < round; i++) usleep(1000);
            Check(g_dumps.load() == round, "dump " + std::to_string(round) + " came back from the handler");
            Check(!g_dumpWhole.load(), "dump " + std::to_string(round) + " was ended by its fault");
        }
        const long before = g_spins.load();
        usleep(20000);
        Check(g_spins.load() > before, "the dumped thread runs on after its dumps");
        g_stop = true;
        pthread_join(worker, nullptr);
    }

    // The stall dump's ordinary case: a walk that does not fault gives under
    // the guard the very stack the unwinder gives without it, from a plain
    // call and from SIGUSR1 on another thread, as platform::PrintBacktrace
    // walks it (_Unwind_Backtrace).
    struct Taken
    {
        void* at[64];
        volatile int n = 0;
    };

    _Unwind_Reason_Code Take(_Unwind_Context* context, void* argument)
    {
        auto* taken = static_cast<Taken*>(argument);
        const uintptr_t pc = _Unwind_GetIP(context);
        if (!pc) return _URC_NO_REASON;
        const int n = taken->n;
        if (n >= 64) return _URC_END_OF_STACK;
        taken->at[n] = reinterpret_cast<void*>(pc);
        taken->n = n + 1;
        return _URC_NO_REASON;
    }

    struct Walks
    {
        Taken plain, guarded;
        bool whole = false;
    };

    [[gnu::noinline]] void WalkBoth(Walks& walks)
    {
        _Unwind_Backtrace(&Take, &walks.plain);
        walks.whole = unwind_guard::Run([&] { _Unwind_Backtrace(&Take, &walks.guarded); });
    }

    // Frames below WalkBoth that the walks must both have.
    [[gnu::noinline]] int Chain(int depth, Walks& walks)
    {
        if (depth == 0) WalkBoth(walks);
        else Chain(depth - 1, walks);
        asm volatile("" ::: "memory");   // no tail call: each level keeps its frame
        return depth;
    }

    void TheSameStack(const Walks& walks, int chain, const std::string& where)
    {
        const int p = walks.plain.n, g = walks.guarded.n;
        Check(walks.whole, where + ": the guarded walk ran to its end");
        // WalkBoth, the chain's levels, and whatever called them.
        Check(p >= chain + 2, where + ": the plain walk has the chain (" + std::to_string(p) + " frames)");
        // The guard's own frames (Run, the lambda) are on top, or inlined.
        Check(g >= p, where + ": the guarded walk has no fewer frames (" + std::to_string(g) + " against " +
                          std::to_string(p) + ")");
        if (g < p || p < 2) return;
        bool same = true;
        for (int i = 1; i < p; i++) same = same && walks.plain.at[i] == walks.guarded.at[g - p + i];
        Check(same, where + ": below WalkBoth the two walks are the same frames");
    }

    void AWholeWalkIsTheSameStackAsWithoutTheGuard()
    {
        Walks walks;
        Chain(6, walks);
        TheSameStack(walks, 6, "a plain call");
    }

    Walks g_signalWalks;
    std::atomic<bool> g_signalWalked{ false };
    std::atomic<bool> g_chainGo{ false };

    void WalkFromSignal(int)
    {
        WalkBoth(g_signalWalks);
        g_signalWalked = true;
    }

    [[gnu::noinline]] int Waiting(int depth)
    {
        if (depth == 0) { while (!g_signalWalked.load()) g_chainGo = true; }
        else Waiting(depth - 1);
        asm volatile("" ::: "memory");
        return depth;
    }

    void* Waits(void*)
    {
        Waiting(4);
        return nullptr;
    }

    void AWholeWalkFromSigusr1IsTheSameStack()
    {
        struct sigaction dump {};
        dump.sa_handler = WalkFromSignal;
        dump.sa_flags = SA_RESTART;
        sigemptyset(&dump.sa_mask);
        sigaction(SIGUSR1, &dump, nullptr);
        pthread_t waiter;
        pthread_create(&waiter, nullptr, Waits, nullptr);
        while (!g_chainGo.load()) usleep(1000);
        pthread_kill(waiter, SIGUSR1);
        pthread_join(waiter, nullptr);
        // Through the signal frame into Waiting's four levels and the thread's start.
        TheSameStack(g_signalWalks, 4, "from SIGUSR1");
    }
}

int main()
{
    g_page = static_cast<char*>(mmap(nullptr, kPage, PROT_READ | PROT_WRITE,
                                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));
    if (g_page == MAP_FAILED)
    {
        std::printf("FAILED: a page mapped\n");
        return 1;
    }
    Install(SIGILL, Fault);
    Install(SIGSEGV, Fault);
    Install(SIGBUS, Fault);

    AWalkThatFaultsEndsWhereItFaulted();
    AFaultOutsideAWalkIsTheHandlers();
    AFaultInAnInnerWalkEndsThatOneOnly();
    AThreadsDumpFromSigusr1Survives();
    AWholeWalkIsTheSameStackAsWithoutTheGuard();
    AWholeWalkFromSigusr1IsTheSameStack();

    if (g_failures)
    {
        std::printf("%d check(s) failed\n", g_failures);
        return 1;
    }
    std::printf("unwind guard: all checks passed\n");
    return 0;
}
