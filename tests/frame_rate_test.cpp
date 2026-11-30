// What paces a limit (runtime/frame_rate.h): the console's blank at 60, at its
// half (30) and at its third (20), the display at its own rate, the limiter
// for the rest; and how many of the display's blanks a frame is shown for.
#include "frame_rate.h"

#include <cstdio>
#include <string>

namespace
{
    int g_failures = 0;

    void Check(bool ok, const std::string& what)
    {
        if (ok) return;
        g_failures++;
        std::printf("FAILED: %s\n", what.c_str());
    }

    struct Case
    {
        uint32_t limit;
        double hz;
        uint32_t consoleBlanks;
        frame_rate::Pacing pacing;
        uint32_t blanksAFrame;
    };
}

int main()
{
    const Case cases[] = {
        { 60, 60.0, 1, frame_rate::kByConsole, 1 },
        { 30, 60.0, 2, frame_rate::kByConsole, 2 },
        { 20, 60.0, 3, frame_rate::kByConsole, 3 },
        // A K56's panel: 60.35 Hz by its blanks.
        { 20, 60.35, 3, frame_rate::kByConsole, 3 },
        { 30, 120.0, 2, frame_rate::kByConsole, 4 },
        { 20, 120.0, 3, frame_rate::kByConsole, 6 },
        // Neither a half nor a third of the console's 60: the limiter's.
        { 15, 60.0, 0, frame_rate::kByLimiter, 4 },
        { 25, 60.0, 0, frame_rate::kByLimiter, 2 },
        { 45, 60.0, 0, frame_rate::kByLimiter, 1 },
        { 120, 120.0, 0, frame_rate::kByDisplay, 1 },
        { 0, 60.0, 0, frame_rate::kByLimiter, 1 },
    };
    for (const Case& c : cases)
    {
        frame_rate::SetLimit(c.limit);
        frame_rate::SetDisplay(c.hz, 1e9 / c.hz);
        const std::string at = "limit " + std::to_string(c.limit) + " at " + std::to_string(c.hz) + " Hz: ";
        Check(frame_rate::ConsoleBlanks() == c.consoleBlanks,
              at + "console blanks " + std::to_string(frame_rate::ConsoleBlanks()));
        Check(frame_rate::Console() == (c.consoleBlanks != 0), at + "whether the console paces it");
#if !defined(AW_TITLE)
        Check(frame_rate::Mode() == c.pacing, at + "pacing " + std::to_string(int(frame_rate::Mode())));
#endif
        Check(frame_rate::BlanksAFrame() == c.blanksAFrame,
              at + "blanks a frame " + std::to_string(frame_rate::BlanksAFrame()));
    }
    // With no display the limit alone says how long a frame is shown.
    frame_rate::SetLimit(20);
    frame_rate::SetDisplay(0.0, 0.0);
    Check(frame_rate::BlanksAFrame() == 1, "no display: one blank a frame");
    Check(frame_rate::ConsoleBlanks() == 3, "no display: the console's third all the same");

    if (g_failures) std::printf("%d checks failed\n", g_failures);
    else std::printf("frame-rate: ok\n");
    return g_failures ? 1 : 0;
}
