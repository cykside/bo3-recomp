// A pixel program whose colour arithmetic may be done in sixteen bits
// (shader::Translate's `relaxed`, vk::pipeline::RelaxedPixels): the texel a
// fetch brings back and what is made of it on its way to the colour are
// marked RelaxedPrecision, the coordinates the fetch reads are not, and
// without the option the module is what it was before there was one, in
// every form a device is given.
//
// The pixel shader is written here, not a title's: one 2D fetch of slot 0
// into r0, and r0 to the colour.
#include "shader_translator.h"

#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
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

    // alloc colours; exec_end 1, 2 (a fetch, then an ALU);
    // tfetch r0.xyzw, r0, tf0 2d; max export0.xyzw, r0, r0.
    const uint32_t kProgram[9] = {
        0x00000000, 0x2001C400, 0x20000001,
        0x38080001, 0x1F1FF688, 0x00004000,
        0xC80F8000, 0x00000000, 0xE2000000,
    };

    constexpr uint32_t kOpDecorate = 71, kRelaxedPrecision = 0;
    constexpr uint32_t kOpImageSampleImplicitLod = 87, kOpImageSampleExplicitLod = 88;

    struct Seen
    {
        std::set<uint32_t> relaxed;
        // Each sample's result and its coordinates.
        std::vector<std::pair<uint32_t, uint32_t>> samples;
    };

    Seen Read(const std::vector<uint32_t>& spirv)
    {
        Seen seen;
        for (size_t at = 5; at < spirv.size() && (spirv[at] >> 16); at += spirv[at] >> 16)
        {
            const uint32_t op = spirv[at] & 0xFFFF;
            if (op == kOpDecorate && spirv[at + 2] == kRelaxedPrecision) seen.relaxed.insert(spirv[at + 1]);
            if (op == kOpImageSampleImplicitLod || op == kOpImageSampleExplicitLod)
                seen.samples.push_back({ spirv[at + 2], spirv[at + 4] });
        }
        return seen;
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
        const auto translate = [&](bool relaxed) {
            return shader::Translate(shader::Type::Pixel, kProgram, std::size(kProgram), false, form.record,
                                     form.constants, shader::VertexOrder::Guest, shader::VertexArena::Storage,
                                     form.arena, 0, false, false, relaxed);
        };
        const std::string name = form.name;
        const shader::Translation plain = translate(false), relaxed = translate(true);
        Check(plain.ok && relaxed.ok, name + ": the program translates both ways");
        if (!plain.ok || !relaxed.ok) continue;
        const shader::Translation before =
            shader::Translate(shader::Type::Pixel, kProgram, std::size(kProgram), false, form.record, form.constants,
                              shader::VertexOrder::Guest, shader::VertexArena::Storage, form.arena);
        Check(plain.spirv == before.spirv, name + ": without the option it is the module it was");
        Check(Read(plain.spirv).relaxed.empty(), name + ": without the option nothing is relaxed");
        const Seen seen = Read(relaxed.spirv);
        Check(!seen.relaxed.empty(), name + ": with the option some of it is relaxed");
        Check(seen.samples.size() == 1, name + ": the program has its one sample");
        for (const auto& [result, coordinates] : seen.samples)
        {
            Check(seen.relaxed.count(result) == 1, name + ": the texel is relaxed");
            Check(seen.relaxed.count(coordinates) == 0, name + ": the coordinates keep their precision");
        }
        Check(relaxed.textureMask == plain.textureMask && relaxed.colourMask == plain.colourMask &&
                  relaxed.interpolatorMask == plain.interpolatorMask,
              name + ": the two read and write the same");
    }

    // A vertex program is the same module either way.
    const shader::Translation vertex = shader::Translate(shader::Type::Vertex, kProgram, std::size(kProgram));
    const shader::Translation vertexRelaxed =
        shader::Translate(shader::Type::Vertex, kProgram, std::size(kProgram), false, shader::PixelRecord::Subgroup,
                          shader::PixelConstants::Arena, shader::VertexOrder::Guest, shader::VertexArena::Storage,
                          shader::PixelArena::Storage, 0, false, false, true);
    Check(vertex.ok == vertexRelaxed.ok && vertex.spirv == vertexRelaxed.spirv, "a vertex program is the same asked or not");

    if (g_failures) std::printf("%d failures\n", g_failures);
    else std::printf("relaxed pixels: all checks passed\n");
    return g_failures ? 1 : 0;
}
