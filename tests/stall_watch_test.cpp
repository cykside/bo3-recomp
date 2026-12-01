// What the stall watchdog counts (runtime/stall_watch.h): no world frame for
// the threshold, but not while the app's pause holds the run, and timing
// starts again at the resume. Times are made up, in microseconds.
#include "stall_watch.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdint>

namespace
{
    constexpr int64_t kSecond = 1000000;
}

int main()
{
    // A stall with no pause: not before the threshold, once at it, once only.
    {
        StallWatch watch(kSecond);
        const int64_t frame = 10 * kSecond;
        assert(!watch.Stalled(frame + kSecond - 1, frame));
        assert(watch.Stalled(frame + kSecond, frame));
        assert(!watch.Stalled(frame + 2 * kSecond, frame));
        // The next frame's stall is another report.
        const int64_t next = frame + 5 * kSecond;
        assert(!watch.Stalled(next + kSecond - 1, next));
        assert(watch.Stalled(next + kSecond, next));
    }

    // Paused for much longer than the threshold: no stall while it lasts, and
    // none on the first look after the resume, the frame loop not having had
    // a frame's time yet.
    {
        StallWatch watch(kSecond);
        const int64_t frame = 10 * kSecond;
        watch.Away(true, frame + 100000);
        assert(watch.Paused());
        for (int64_t t = frame + kSecond; t <= frame + 600 * kSecond; t += kSecond)
            assert(!watch.Stalled(t, frame));
        const int64_t resumed = frame + 600 * kSecond;
        watch.Away(false, resumed);
        assert(!watch.Paused());
        assert(!watch.Stalled(resumed, frame));
        assert(!watch.Stalled(resumed + kSecond - 1, frame));
        // The gap a frame after the resume closes is the time since the resume.
        assert(watch.SinceUs(resumed + 30000, frame) == 30000);
    }

    // A real stall after the resume still fires, a threshold after the resume
    // and not before.
    {
        StallWatch watch(kSecond);
        const int64_t frame = 10 * kSecond;
        watch.Away(true, frame + 100000);
        const int64_t resumed = frame + 600 * kSecond;
        watch.Away(false, resumed);
        assert(!watch.Stalled(resumed + kSecond - 1, frame));
        assert(watch.Stalled(resumed + kSecond, frame));
        assert(!watch.Stalled(resumed + 3 * kSecond, frame));
    }

    // A frame after the resume is a stall's frame as any other: it comes, then
    // none does.
    {
        StallWatch watch(kSecond);
        const int64_t frame = 10 * kSecond;
        watch.Away(true, frame + 100000);
        watch.Away(false, frame + 600 * kSecond);
        const int64_t back = frame + 600 * kSecond + 20000;
        assert(!watch.Stalled(back + kSecond - 1, back));
        assert(watch.Stalled(back + kSecond, back));
    }

    // Held for a short time: the frame that was already late before the pause
    // is not carried over, and a stall does not fire within the pause itself.
    {
        StallWatch watch(kSecond);
        const int64_t frame = 10 * kSecond;
        assert(!watch.Stalled(frame + kSecond / 2, frame));
        watch.Away(true, frame + kSecond / 2);
        assert(!watch.Stalled(frame + 3 * kSecond, frame));
        watch.Away(false, frame + 3 * kSecond);
        assert(!watch.Stalled(frame + 3 * kSecond + kSecond / 2, frame));
        assert(watch.Stalled(frame + 4 * kSecond, frame));
    }

    // No pause ever: the gap between two frames is the plain difference.
    {
        StallWatch watch(kSecond);
        assert(watch.SinceUs(5 * kSecond, 4 * kSecond) == kSecond);
    }
    return 0;
}
