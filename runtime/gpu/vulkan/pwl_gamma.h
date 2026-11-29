#pragma once
// The console's gamma curve, the numbers alone (tests/pwl_gamma_test.cpp);
// the shader translator emits both directions from them.
//
// An 8_8_8_8_GAMMA surface does not hold sRGB. Xenos keeps a ten-bit linear
// value in eight bits with a curve of four straight pieces, each half as
// steep as the one before: a pixel shader's colour goes through it into such
// a target, and a fetch whose component signs say `gamma` goes back through
// it. Follows Xenia's LinearToPWLGamma and PWLGammaToLinear (BSD-3), which
// its translators apply to a gamma target's colour and to every fetch that
// says `gamma`.
//
// sRGB is close to it in the bright half and not in the dark one: a stored
// 10 of 255 is linear 0.0098 here and 0.0030 as sRGB, 32 is 0.031 and 0.014,
// 128 is 0.25 and 0.22. A copy written with this curve and read back as
// sRGB loses up to two thirds of its dark values at every hop.

namespace vk::pwl
{
    // The linear value counts to 1023, the stored one to 255.
    constexpr float kLinearSteps = 1023.0f;
    constexpr float kStoredSteps = 255.0f;

    // A piece: where it begins in stored and in linear steps, and how many
    // linear steps one stored step is worth there.
    struct Piece { float stored, linear, slope; };
    constexpr Piece kPieces[4] = {
        {   0.0f,   0.0f, 1.0f },
        {  64.0f,  64.0f, 2.0f },
        {  96.0f, 128.0f, 4.0f },
        { 192.0f, 512.0f, 8.0f },
    };

    // The stored step at which a piece's line crosses linear zero: 0, 32,
    // 64, 128.
    constexpr float Offset(const Piece& piece) { return piece.stored - piece.linear / piece.slope; }

    // What a fetch that says `gamma` returns for a stored value of 0 to 1.
    // The top of the curve is 1016 of 1023: Xenia adds the steps the hardware
    // rounds in above (seven at the top), this does not.
    constexpr float Linear(float stored)
    {
        const float steps = stored * kStoredSteps;
        const Piece& piece = steps >= kPieces[2].stored ? (steps >= kPieces[3].stored ? kPieces[3] : kPieces[2])
                                                        : (steps >= kPieces[1].stored ? kPieces[1] : kPieces[0]);
        return (steps - Offset(piece)) * (piece.slope / kLinearSteps);
    }

    // What a gamma target stores for a pixel shader's colour: saturated, and
    // rounded down to a whole stored step.
    constexpr float Stored(float linear)
    {
        linear = linear >= 0.0f ? (linear <= 1.0f ? linear : 1.0f) : 0.0f;   // a NaN is zero
        const Piece& piece = linear >= kPieces[2].linear / kLinearSteps
            ? (linear >= kPieces[3].linear / kLinearSteps ? kPieces[3] : kPieces[2])
            : (linear >= kPieces[1].linear / kLinearSteps ? kPieces[1] : kPieces[0]);
        const float stepped = float(int(linear * (kLinearSteps / piece.slope)));
        return stepped * (1.0f / kStoredSteps) + Offset(piece) / kStoredSteps;
    }
}
