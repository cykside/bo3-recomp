// A vertex position with a NaN in it is clipped in the shader where the
// translator is asked to (shader::Translate's finitePosition, set on a Mali by
// vk::pipeline::FinitePosition), and nowhere else is a module changed.
//
// A title computes a NaN position on purpose to throw a vertex away. The
// vertex program 798D0AC0CE591FE9 of Modern Warfare 2 and Advanced Warfare
// sets r0.x to the largest float (PRED_SET_CLRs) and exports the square root
// of its negative (SQRT_IEEE of -|r0.x|) to the position. Mesa folds that to
// a constant (nan, nan, nan, nan), and a Mali-G610's compiler at r32p1 aborts
// the whole process on it: "LLVM ERROR: Cannot select ... In function
// __start__position_shader" (aw-recomp #2).
//
// The program here is the same two instructions, written from their fields
// (xenos_ucode.h) rather than taken from a title.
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

    // ---- the program, from its fields --------------------------------------

    // A control flow instruction's 48 bits: word0, and the low 16 bits of word1.
    struct Flow { uint32_t word0, word1; };
    constexpr uint32_t kCfExecEnd = 2, kCfAlloc = 12;
    constexpr uint32_t kAllocPosition = 1, kAllocInterpolators = 2;
    constexpr Flow Alloc(uint32_t type) { return { 0, (kCfAlloc << 12) | (type << 9) }; }
    constexpr Flow ExecEnd(uint32_t address, uint32_t count) { return { address | (count << 12), kCfExecEnd << 12 }; }
    constexpr Flow kNop{ 0, 0 };

    // An ALU pair's three words (xenos::Alu).
    struct AluFields
    {
        uint32_t vectorDest = 0, scalarDest = 0;
        bool exportTo = false;
        uint32_t vectorMask = 0, scalarMask = 0, scalarOp = 0, vectorOp = 0;
        uint32_t swizzle3 = 0;          // source 3's, component-relative
        bool negate3 = false;
        uint32_t register3 = 0;         // bit 7: the absolute value
    };
    void Emit(std::vector<uint32_t>& out, const AluFields& f)
    {
        out.push_back(f.vectorDest | (f.scalarDest << 8) | (uint32_t(f.exportTo) << 15) | (f.vectorMask << 16) |
                      (f.scalarMask << 20) | (f.scalarOp << 26));
        out.push_back(f.swizzle3 | (uint32_t(f.negate3) << 24));
        out.push_back(f.register3 | (f.vectorOp << 24) | (7u << 29));   // all three sources temporaries
    }
    void Emit(std::vector<uint32_t>& out, const Flow& a, const Flow& b)
    {
        out.push_back(a.word0);
        out.push_back(a.word1 | (b.word0 << 16));
        out.push_back((b.word0 >> 16) | (b.word1 << 16));
    }

    constexpr uint32_t kScalarPredSetClr = 33, kScalarSqrtIeee = 40, kVectorMax = 2;
    constexpr uint32_t kExportPosition = 62;
    constexpr uint32_t kSwizzleXXXX = 0x6C;   // x, then (3+1), (2+2), (1+3): x each time

    // alloc interpolators; alloc position; exec_end 2, 2 (two ALU pairs);
    //   PRED_SET_CLRs r0.x
    //   SQRT_IEEE export62.xyzw, -|r0.x|
    std::vector<uint32_t> DiscardingProgram()
    {
        std::vector<uint32_t> p;
        Emit(p, Alloc(kAllocInterpolators), Alloc(kAllocPosition));
        Emit(p, ExecEnd(2, 2), kNop);
        AluFields clear;
        clear.scalarMask = 1;
        clear.scalarOp = kScalarPredSetClr;
        clear.vectorOp = kVectorMax;
        Emit(p, clear);
        AluFields root;
        root.vectorDest = kExportPosition;
        root.exportTo = true;
        root.scalarMask = 0xF;
        root.scalarOp = kScalarSqrtIeee;
        root.vectorOp = kVectorMax;
        root.swizzle3 = kSwizzleXXXX;
        root.negate3 = true;
        root.register3 = 0x80;
        Emit(p, root);
        p.resize(p.size() + 3, 0);
        return p;
    }

    // alloc colours; exec_end 1, 2 (a fetch, then an ALU);
    // tfetch r0.xyzw, r0, tf0 2d; max export0.xyzw, r0, r0. A pixel program,
    // which the option leaves alone.
    const uint32_t kPixel[9] = {
        0x00000000, 0x2001C400, 0x20000001,
        0x38080001, 0x1F1FF688, 0x00004000,
        0xC80F8000, 0x00000000, 0xE2000000,
    };

    // ---- the module --------------------------------------------------------

    constexpr uint32_t kOpConstant = 43, kOpCompositeConstruct = 80, kOpStore = 62, kOpDecorate = 71,
                       kOpLoad = 61, kOpSelect = 169, kOpAny = 154, kOpUGreaterThan = 172, kOpBitwiseAnd = 199,
                       kOpBitcast = 124;
    constexpr uint32_t kDecorationBuiltIn = 11, kBuiltInPosition = 0;

    struct Instruction { uint32_t op; std::vector<uint32_t> operands; };   // operands after the result id

    struct Module
    {
        uint32_t position = 0;
        std::map<uint32_t, uint32_t> constants;          // id -> its bits
        std::map<uint32_t, Instruction> results;         // id -> what made it (with a result type)
        std::vector<std::pair<uint32_t, uint32_t>> stores;
        unsigned count[256] = {};
    };

    Module Read(const std::vector<uint32_t>& words)
    {
        Module m;
        for (size_t at = 5; at < words.size();)
        {
            const uint32_t n = words[at] >> 16, op = words[at] & 0xFFFF;
            if (!n || at + n > words.size()) break;
            const uint32_t* operand = &words[at + 1];
            if (op < 256) m.count[op]++;
            if (op == kOpDecorate && n >= 4 && operand[1] == kDecorationBuiltIn && operand[2] == kBuiltInPosition)
                m.position = operand[0];
            else if (op == kOpConstant && n == 4) m.constants[operand[1]] = operand[2];
            else if (op == kOpStore && n >= 3) m.stores.emplace_back(operand[0], operand[1]);
            if (op != kOpStore && op != kOpDecorate && n >= 3)
                m.results[operand[1]] = { op, std::vector<uint32_t>(operand + 2, operand + n - 1) };
            at += n;
        }
        return m;
    }

    const Instruction* Made(const Module& m, uint32_t id, uint32_t op)
    {
        const auto it = m.results.find(id);
        return it != m.results.end() && it->second.op == op ? &it->second : nullptr;
    }

    // The four bits of a construct of one constant four times, or false.
    bool SplatOf(const Module& m, uint32_t id, uint32_t& bits)
    {
        const Instruction* c = Made(m, id, kOpCompositeConstruct);
        if (!c || c->operands.size() != 4) return false;
        for (uint32_t part : c->operands)
            if (part != c->operands[0] || !m.constants.count(part)) return false;
        bits = m.constants.at(c->operands[0]);
        return true;
    }

    float AsFloat(uint32_t bits) { float f; std::memcpy(&f, &bits, 4); return f; }

    // The guard: Select(bvec4(Any(UGreaterThan(Bitcast(load) & 0x7FFFFFFF,
    // 0x7F800000))), (x, y, z, w) finite and clipped, load), the load being of
    // the position. How many of them the module has, and each is checked.
    unsigned Guards(const Module& m)
    {
        unsigned guards = 0;
        for (const auto& [id, select] : m.results)
        {
            if (select.op != kOpSelect || select.operands.size() != 3) continue;
            const Instruction* condition = Made(m, select.operands[0], kOpCompositeConstruct);
            const Instruction* any = condition && condition->operands.size() == 4
                                         ? Made(m, condition->operands[0], kOpAny) : nullptr;
            const Instruction* greater = any ? Made(m, any->operands[0], kOpUGreaterThan) : nullptr;
            const Instruction* magnitude = greater ? Made(m, greater->operands[0], kOpBitwiseAnd) : nullptr;
            const Instruction* bitcast = magnitude ? Made(m, magnitude->operands[0], kOpBitcast) : nullptr;
            const Instruction* load = bitcast ? Made(m, bitcast->operands[0], kOpLoad) : nullptr;
            if (!load) continue;
            guards++;
            uint32_t mask = 0, infinity = 0;
            Check(SplatOf(m, magnitude->operands[1], mask) && mask == 0x7FFFFFFFu, "the guard masks off the sign");
            Check(SplatOf(m, greater->operands[1], infinity) && infinity == 0x7F800000u,
                  "the guard tests for more than an infinity: a NaN");
            Check(load->operands[0] == m.position, "the guard reads the position");
            Check(bitcast->operands[0] == select.operands[2], "the guard keeps the position it tested otherwise");
            const Instruction* clipped = Made(m, select.operands[1], kOpCompositeConstruct);
            float part[4] = {};
            bool literals = clipped && clipped->operands.size() == 4;
            for (size_t i = 0; literals && i < 4; i++)
            {
                literals = m.constants.count(clipped->operands[i]) != 0;
                if (literals) part[i] = AsFloat(m.constants.at(clipped->operands[i]));
            }
            Check(literals, "a NaN position becomes four literals");
            bool finite = literals;
            for (float f : part) finite = finite && std::isfinite(f);
            Check(finite, "none of them is a NaN or an infinity");
            Check(part[3] > 0.0f && std::fabs(part[0]) > 1.0e6f * part[3] && std::fabs(part[1]) > 1.0e6f * part[3],
                  "x and y lie far beyond w, so the vertex is clipped after the window transform too");
        }
        return guards;
    }

    shader::Translation Vertex(const std::vector<uint32_t>& program, bool finite, bool texels = false,
                               bool host = false)
    {
        return shader::Translate(shader::Type::Vertex, program.data(), program.size(), false,
                                 shader::PixelRecord::Subgroup, shader::PixelConstants::Arena,
                                 host ? shader::VertexOrder::Host : shader::VertexOrder::Guest,
                                 texels ? shader::VertexArena::Texels : shader::VertexArena::Storage,
                                 shader::PixelArena::Storage, 0, finite);
    }
}

int main()
{
    const std::vector<uint32_t> program = DiscardingProgram();

    // Off: the module is the one the call without the option makes, word for
    // word, in each vertex form, and it has no guard.
    const shader::Translation plain = shader::Translate(shader::Type::Vertex, program.data(), program.size());
    Check(plain.ok, "the program translates: " + plain.error);
    if (!plain.ok) return 1;
    for (int form = 0; form < 4; form++)
        Check(Vertex(program, false, form & 1, form & 2).spirv ==
                  shader::Translate(shader::Type::Vertex, program.data(), program.size(), false,
                                    shader::PixelRecord::Subgroup, shader::PixelConstants::Arena,
                                    (form & 2) ? shader::VertexOrder::Host : shader::VertexOrder::Guest,
                                    (form & 1) ? shader::VertexArena::Texels : shader::VertexArena::Storage)
                      .spirv,
              "without the option a vertex module is what it was (form " + std::to_string(form) + ")");
    const Module off = Read(plain.spirv);
    Check(off.position != 0, "the module declares a position");
    Check(Guards(off) == 0 && off.count[kOpUGreaterThan] == 0, "without the option there is no guard");

    // On: the program's own export reaches the position, and the window
    // transform reads it through the guard.
    for (int form = 0; form < 4; form++)
    {
        const shader::Translation guarded = Vertex(program, true, form & 1, form & 2);
        Check(guarded.ok, "the program translates with the option: " + guarded.error);
        if (!guarded.ok) continue;
        const Module on = Read(guarded.spirv);
        Check(Guards(on) == 1, "with the option the position goes through one guard (form " +
                                   std::to_string(form) + ")");
        // The last store to the position is the window transform's, made of
        // the guarded value: its w is the select's.
        uint32_t last = 0;
        unsigned positionStores = 0;
        for (const auto& [pointer, value] : on.stores)
            if (pointer == on.position) { last = value; positionStores++; }
        const Instruction* transform = Made(on, last, kOpCompositeConstruct);
        const Instruction* w = transform && transform->operands.size() == 4
                                   ? &on.results.at(transform->operands[3]) : nullptr;
        Check(w && w->operands.size() >= 1 && Made(on, w->operands[0], kOpSelect),
              "the window transform reads the guarded position");
        Check(positionStores == 2, "the program's export writes the position, then the window transform");
    }

    // A pixel program is not touched by the option.
    const shader::Translation pixel = shader::Translate(shader::Type::Pixel, kPixel, std::size(kPixel));
    Check(pixel.ok, "the pixel program translates: " + pixel.error);
    Check(pixel.spirv == shader::Translate(shader::Type::Pixel, kPixel, std::size(kPixel), false,
                                           shader::PixelRecord::Subgroup, shader::PixelConstants::Arena,
                                           shader::VertexOrder::Guest, shader::VertexArena::Storage,
                                           shader::PixelArena::Storage, 0, true).spirv,
          "a pixel module is the same with the option");

    if (g_failures) return 1;
    std::printf("vertex position: ok\n");
    return 0;
}
