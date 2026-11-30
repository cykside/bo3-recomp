#pragma once

// A stack walk that a fault inside it ends, instead of the process.
//
// The runtime writes thread stacks from signal handlers: every thread's when
// play stops for a second (stutters.cpp, a level loading is one), and its own
// when it crashes (crash.cpp). The unwinder authenticates each signed return
// address it steps over (autia1716 with the frame's CFA, libunwind's
// DwarfInstructions::stepWithDwarf). A thread stopped by a signal can be
// anywhere -- in an epilogue, in code whose unwind tables are not exact --
// and there a check can fail. Without FEAT_FPAC that leaves a bad address and
// the walk ends; a processor with it (a Snapdragon SM8845's) raises SIGILL
// with ILL_ILLOPN at the check, and the process died of the diagnostic
// (case C0062: MW3 0.1.16, libmw3.so+0x55604c, as level sp_intro loaded).
//
// Run calls walk(); a fault handler that calls Leave on the same thread while
// walk() runs comes back out of Run, which then returns false. Nothing the
// walk holds is released: it must hold no lock when it can fault (the
// unwinder's lookups are done before it steps).
#include <csetjmp>

namespace unwind_guard
{
    namespace detail
    {
        inline thread_local sigjmp_buf* t_out = nullptr;
    }

    // True when walk() returned, false when a fault ended it.
    template <typename Walk>
    bool Run(Walk&& walk)
    {
        sigjmp_buf out;
        // A walk inside a walk: a handler that interrupted this thread's own.
        sigjmp_buf* const outer = detail::t_out;
        // The mask is saved too: Leave runs in the fault's handler, with the
        // fault's signal blocked, and the next walk has to be able to take it.
        if (sigsetjmp(out, 1) != 0)
        {
            detail::t_out = outer;
            return false;
        }
        detail::t_out = &out;
        walk();
        detail::t_out = outer;
        return true;
    }

    // From a fault handler: inside Run on this thread, ends the walk and does
    // not return; anywhere else, returns false and the fault is the
    // handler's.
    inline bool Leave()
    {
        sigjmp_buf* const out = detail::t_out;
        if (!out) return false;
        siglongjmp(*out, 1);
    }
}
