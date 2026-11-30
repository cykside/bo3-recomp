// A pixel program built without the alpha test (shader::Translate's
// `untested`, bindings::UntestedProgram), which a Mali draws with where the
// title has the test off: it has no discard at all, so the GPU tests and
// writes the depth before it runs the program; the program built with the
// test has one, and is the module it was before there was the option, in
// every form a device is given. And the name the one without goes by, which
// is neither the program's own nor one of its read-back names.
//
// The pixel shader is written here, not a title's: one 2D fetch of slot 0
// into r0, and r0 to the colour.
#include "bindings.h"
#include "shader_translator.h"

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace bindings = vk::bindings;

namespace
{
    int g_failures = 0;

    void Check(bool ok, const std::string& what)
    {
        if (ok) return;
        g_failures++;
        std::printf("FAILED: %s\n", what.c_str());
    }

    // alloc colours; exec_end 1, 2 (a fetch, then an ALU);
    // tfetch r0.xyzw, r0, tf0 2d; max export0.xyzw, r0, r0.
    const uint32_t kProgram[9] = {
        0x00000000, 0x2001C400, 0x20000001,
        0x38080001, 0x1F1FF688, 0x00004000,
        0xC80F8000, 0x00000000, 0xE2000000,
    };

    // How many OpKill a module has.
    uint32_t Kills(const std::vector<uint32_t>& spirv)
    {
        constexpr uint32_t kOpKill = 252;
        uint32_t kills = 0;
        for (size_t at = 5; at < spirv.size() && (spirv[at] >> 16); at += spirv[at] >> 16)
            if ((spirv[at] & 0xFFFF) == kOpKill) kills++;
        return kills;
    }
}

int main()
{
    struct Form { const char* name; shader::PixelRecord record; shader::PixelConstants constants; shader::PixelArena arena; };
    const Form forms[] = {
        { "a record a subgroup, constants in the arena", shader::PixelRecord::Subgroup, shader::PixelConstants::Arena,
          shader::PixelArena::Storage },
        { "a record a subgroup, constants uniform", shader::PixelRecord::Subgroup, shader::PixelConstants::Uniform,
          shader::PixelArena::Storage },
        { "a record a pixel, constants uniform (a Mali's)", shader::PixelRecord::Pixel, shader::PixelConstants::Uniform,
          shader::PixelArena::Storage },
        { "the arena as texels", shader::PixelRecord::Subgroup, shader::PixelConstants::Uniform,
          shader::PixelArena::Texels },
    };
    for (const Form& form : forms)
    {
        const auto translate = [&](bool untested) {
            return shader::Translate(shader::Type::Pixel, kProgram, std::size(kProgram), false, form.record,
                                     form.constants, shader::VertexOrder::Guest, shader::VertexArena::Storage,
                                     form.arena, 0, false, untested);
        };
        const std::string name = form.name;
        const shader::Translation tested = translate(false), untested = translate(true);
        Check(tested.ok && untested.ok, name + ": the program translates both ways");
        if (!tested.ok || !untested.ok) continue;
        const shader::Translation before =
            shader::Translate(shader::Type::Pixel, kProgram, std::size(kProgram), false, form.record, form.constants,
                              shader::VertexOrder::Guest, shader::VertexArena::Storage, form.arena);
        Check(tested.spirv == before.spirv, name + ": with the test it is the module it was without the option");
        Check(Kills(tested.spirv) == 1, name + ": with the test it has the test's discard");
        Check(Kills(untested.spirv) == 0, name + ": without the test it has no discard");
        Check(!tested.kills && !untested.kills, name + ": neither is a program with a kill of its own");
        Check(untested.textureMask == tested.textureMask && untested.colourMask == tested.colourMask &&
                  untested.interpolatorMask == tested.interpolatorMask,
              name + ": the two read and write the same");
    }

    // A vertex program has no alpha test and is the same module either way.
    const shader::Translation vertex = shader::Translate(shader::Type::Vertex, kProgram, std::size(kProgram));
    const shader::Translation vertexUntested =
        shader::Translate(shader::Type::Vertex, kProgram, std::size(kProgram), false, shader::PixelRecord::Subgroup,
                          shader::PixelConstants::Arena, shader::VertexOrder::Guest, shader::VertexArena::Storage,
                          shader::PixelArena::Storage, 0, false, true);
    Check(vertex.ok == vertexUntested.ok && vertex.spirv == vertexUntested.spirv, "a vertex program is the same asked or not");

    // The name: its own inverse, never the program's own, and never one of
    // the names of a program built to undo the curve in some slots, of which
    // it has one for each of those again.
    for (uint64_t hash : { 0ull, 0x9E3779B97F4A7C15ull, 0xFFFFFFFFFFFFFFF0ull, 0x554E544500000000ull })
        for (uint32_t slots : { 0u, 1u, 0x8000u, 0x80000001u, 0xFFFFFFFFu })
        {
            const uint64_t tested = bindings::ReadBackProgram(hash, slots);
            const uint64_t name = bindings::UntestedProgram(tested);
            uint32_t back = 1234;
            Check(bindings::UntestedProgram(name) == tested, "the name without the test gives the name with it back");
            Check(!bindings::ReadBackSlots(name, hash, back), "a name without the test is not one with it");
            back = 1234;
            Check(bindings::ReadBackSlots(bindings::UntestedProgram(name), hash, back) && back == slots,
                  "and gives the slots back as the name with the test does");
        }

    if (g_failures) std::printf("%d failures\n", g_failures);
    else std::printf("untested program: all checks passed\n");
    return g_failures ? 1 : 0;
}
