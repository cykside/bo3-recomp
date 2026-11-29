// A vertex shader's position starts defined, and clipped, not undefined
// (runtime/gpu/vulkan/shader_translator.cpp).
//
// A program that exports no position (a memory-export program draws as a
// point list and writes guest memory, which is dropped) left the position
// undefined, and the window transform that ends every vertex shader reads it.
// Drivers fold an undefined value to a NaN constant, and a Mali's compiler
// before r38 aborts the process on one: a Mali-G610 at r32p1 printed
// "LLVM ERROR: Cannot select ... In function __start__position_shader" in
// the vertex program 798D0AC0CE591FE9 of Advanced Warfare and Modern
// Warfare 2 (aw-recomp #2). Mesa's own dump of that module showed the
// position as a load_const of (nan, nan, nan, nan).
//
// The program here is written for the test, not a title's: it exports
// interpolator 0 and nothing else, so the module's position is whatever the
// translator gives one the program leaves alone.
#include "shader_translator.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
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

    constexpr uint32_t kOpConstant = 43, kOpCompositeConstruct = 80, kOpStore = 62, kOpDecorate = 71, kOpUndef = 1;
    constexpr uint32_t kDecorationBuiltIn = 11, kBuiltInPosition = 0;

    // alloc colours; exec_end 1, 2 (a fetch, then an ALU);
    // tfetch r0.xyzw, r0, tf0 2d; max export0.xyzw, r0, r0.
    // Not a program a title has: its only export is interpolator 0.
    const uint32_t kNoPosition[9] = {
        0x00000000, 0x2001C400, 0x20000001,
        0x38080001, 0x1F1FF688, 0x00004000,
        0xC80F8000, 0x00000000, 0xE2000000,
    };
    // The same with the export to the position (62) in place of interpolator 0.
    const uint32_t kPosition[9] = {
        0x00000000, 0x2001C400, 0x20000001,
        0x38080001, 0x1F1FF688, 0x00004000,
        0xC80F803E, 0x00000000, 0xE2000000,
    };

    struct Module
    {
        uint32_t position = 0;
        bool undef = false;
        std::map<uint32_t, uint32_t> constants;                         // id -> its bits
        std::map<uint32_t, std::vector<uint32_t>> composites;           // id -> constituents
        std::vector<std::pair<uint32_t, uint32_t>> stores;              // (pointer, value), in order
    };

    Module Read(const std::vector<uint32_t>& words)
    {
        Module m;
        for (size_t at = 5; at < words.size();)
        {
            const uint32_t count = words[at] >> 16, op = words[at] & 0xFFFF;
            if (!count || at + count > words.size()) break;
            const uint32_t* operand = &words[at + 1];
            if (op == kOpDecorate && count >= 4 && operand[1] == kDecorationBuiltIn && operand[2] == kBuiltInPosition)
                m.position = operand[0];
            else if (op == kOpConstant && count == 4) m.constants[operand[1]] = operand[2];
            else if (op == kOpCompositeConstruct && count >= 4)
                m.composites[operand[1]].assign(operand + 2, operand + count - 1);
            else if (op == kOpStore && count >= 3) m.stores.emplace_back(operand[0], operand[1]);
            else if (op == kOpUndef) m.undef = true;
            at += count;
        }
        return m;
    }
}

int main()
{
    const shader::Translation vertex =
        shader::Translate(shader::Type::Vertex, kNoPosition, std::size(kNoPosition));
    Check(vertex.ok, "the vertex program translates: " + vertex.error);
    if (!vertex.ok) return 1;

    const Module m = Read(vertex.spirv);
    Check(m.position != 0, "the module declares a position");
    Check(!m.undef, "the module has no OpUndef");

    // The first thing written to the position is four finite literals, x and
    // y beyond w: a vertex the clipper throws out, not an undefined one.
    bool first = false;
    for (const auto& [pointer, value] : m.stores)
    {
        if (pointer != m.position) continue;
        first = true;
        const auto composite = m.composites.find(value);
        float part[4] = {};
        bool literals = composite != m.composites.end() && composite->second.size() == 4;
        for (size_t i = 0; literals && i < 4; i++)
        {
            const auto constant = m.constants.find(composite->second[i]);
            literals = constant != m.constants.end();
            if (literals) std::memcpy(&part[i], &constant->second, 4);
        }
        Check(literals, "a program that exports no position leaves it at four literals");
        if (literals)
        {
            bool finite = true;
            for (float f : part) finite = finite && std::isfinite(f);
            Check(finite, "none of them is a NaN or an infinity");
            Check(part[3] > 0.0f && std::fabs(part[0]) > part[3] && std::fabs(part[1]) > part[3],
                  "x and y lie beyond w, so the vertex is clipped");
        }
        break;
    }
    Check(first, "the position is written before the program runs");

    // A program that exports the position is translated as before: nothing
    // written ahead of its own export, so no far-away constant in the module.
    const shader::Translation exporting =
        shader::Translate(shader::Type::Vertex, kPosition, std::size(kPosition));
    Check(exporting.ok, "the exporting program translates: " + exporting.error);
    if (exporting.ok)
    {
        const Module e = Read(exporting.spirv);
        const float away = 1.0e30f;
        uint32_t awayBits;
        std::memcpy(&awayBits, &away, 4);
        bool far = false;
        for (const auto& [id, bits] : e.constants) far = far || bits == awayBits;
        Check(!far, "a program that exports the position gets no position written ahead of it");
        bool stored = false;
        for (const auto& [pointer, value] : e.stores) stored = stored || pointer == e.position;
        Check(stored, "its own export writes the position");
    }

    if (g_failures) return 1;
    std::printf("vertex position: ok\n");
    return 0;
}
