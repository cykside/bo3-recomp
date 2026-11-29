// The console's gamma curve (runtime/gpu/vulkan/pwl_gamma.h), whose numbers
// the shader translator emits both ways: what a gamma target stores for a
// colour, and what a fetch that says `gamma` makes of a stored value. A
// resolve's copy read back as sRGB instead lost Modern Warfare 2 and 3 the
// soft edge of their glow (bindings::kPiecewiseReadBack).
#include "pwl_gamma.h"

#include <cmath>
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

    bool Near(float a, float b, float within) { return std::fabs(a - b) <= within; }

    // What an sRGB view returns for the same stored value.
    float Srgb(float stored)
    {
        return stored <= 0.04045f ? stored / 12.92f : std::pow((stored + 0.055f) / 1.055f, 2.4f);
    }

    // Xenia's PWLGammaToLinear, of a stored step, in linear steps before the
    // hardware's rounding it adds on top.
    float XeniaSteps(int stored)
    {
        const float scale = stored >= 96 ? (stored >= 192 ? 8.0f : 4.0f) : (stored >= 64 ? 2.0f : 1.0f);
        const float offset = stored >= 96 ? (stored >= 192 ? -1024.0f : -256.0f) : (stored >= 64 ? -64.0f : 0.0f);
        return float(stored) * scale + offset;
    }
}

int main()
{
    using namespace vk::pwl;

    // The pieces join, each half as steep as the one before, and end at 255
    // one stored step short of 1024.
    for (int i = 1; i < 4; i++)
    {
        const Piece& before = kPieces[i - 1];
        const Piece& piece = kPieces[i];
        Check(before.linear + (piece.stored - before.stored) * before.slope == piece.linear,
              "piece " + std::to_string(i) + " begins where the one before ends");
        Check(piece.slope == before.slope * 2.0f, "piece " + std::to_string(i) + " is half as steep");
    }
    Check(kPieces[3].linear + (256.0f - kPieces[3].stored) * kPieces[3].slope == 1024.0f, "the curve ends at 1024");
    Check(Offset(kPieces[0]) == 0.0f && Offset(kPieces[1]) == 32.0f && Offset(kPieces[2]) == 64.0f &&
          Offset(kPieces[3]) == 128.0f, "the pieces' offsets");

    // Every stored value comes back as Xenia has it, and rises.
    float last = -1.0f;
    for (int stored = 0; stored < 256; stored++)
    {
        const float linear = Linear(float(stored) / 255.0f);
        Check(Near(linear * 1023.0f, XeniaSteps(stored), 0.01f), "stored " + std::to_string(stored) + " as Xenia has it");
        Check(linear > last, "stored " + std::to_string(stored) + " is above the one before");
        last = linear;
    }
    Check(Linear(0.0f) == 0.0f, "black is black");
    Check(Near(Linear(1.0f), 1016.0f / 1023.0f, 1e-6f), "white is 1016 of 1023");

    // What was drawn is what is read: a stored value's linear one is stored
    // as that value again, so a copy survives any number of hops.
    for (int stored = 0; stored < 256; stored++)
    {
        const float linear = Linear(float(stored) / 255.0f);
        // A hair above, for the value the shader's own arithmetic lands on.
        const float again = Stored(linear + 1e-5f) * 255.0f;
        Check(Near(again, float(stored), 0.01f),
              "stored " + std::to_string(stored) + " read and drawn again is " + std::to_string(again));
    }

    // A colour goes in rounded down to a stored step, saturated, a NaN as
    // black.
    Check(Stored(0.0f) == 0.0f, "black is stored as 0");
    Check(Near(Stored(1.0f) * 255.0f, 255.0f, 0.01f), "white is stored as 255");
    Check(Near(Stored(7.0f) * 255.0f, 255.0f, 0.01f), "above white is stored as 255");
    Check(Stored(-1.0f) == 0.0f, "below black is stored as 0");
    Check(Stored(std::nanf("")) == 0.0f, "a NaN is stored as 0");
    Check(Near(Stored(0.01f) * 255.0f, 10.0f, 0.01f), "linear 0.01 is stored as 10");
    Check(Near(Stored(0.25f) * 255.0f, 127.0f, 0.01f), "linear 0.25 is stored as 127");
    for (int steps = 0; steps < 1024; steps++)
    {
        const float linear = float(steps) / 1023.0f;
        const float back = Linear(Stored(linear));
        Check(back <= linear + 1e-6f && linear - back < 8.0f / 1023.0f + 1e-6f,
              "linear step " + std::to_string(steps) + " comes back within its stored step");
    }

    // Why it is not an sRGB view: the dark half reads back up to three times
    // darker, the bright half within a seventh.
    Check(Srgb(10.0f / 255.0f) < 0.32f * Linear(10.0f / 255.0f), "stored 10 as sRGB is under a third");
    Check(Srgb(32.0f / 255.0f) < 0.5f * Linear(32.0f / 255.0f), "stored 32 as sRGB is under a half");
    for (int stored = 1; stored < 64; stored++)
        Check(Srgb(float(stored) / 255.0f) < 0.82f * Linear(float(stored) / 255.0f),
              "stored " + std::to_string(stored) + " as sRGB is darker");
    for (int stored = 96; stored < 256; stored++)
    {
        const float ratio = Srgb(float(stored) / 255.0f) / Linear(float(stored) / 255.0f);
        Check(ratio > 0.85f && ratio < 1.06f, "stored " + std::to_string(stored) + " as sRGB is near");
    }

    if (g_failures) return 1;
    std::printf("pwl gamma: ok\n");
    return 0;
}
