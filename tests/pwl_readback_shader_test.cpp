// What the shader translator emits after a pixel shader's texture fetch for
// a resolve's copy read back through the console's curve
// (bindings::kPiecewiseReadBack), run here on the instructions themselves:
// with the handle's kHandlePiecewise bit clear, which is every fetch but a
// resolve's 8-bit colour copy fetched with `gamma` signs, the texel comes out
// bit for bit as the sampler gave it; with it set, the colour is pwl::Linear's
// and the alpha is untouched. And the rule that sets the bit
// (bindings::PiecewiseReadBack).
//
// And that only the fetches of the slots asked for have any of it
// (shader::Translation::readBack): a program asked for none is the one
// translated before there was a read-back, a program with two fetches asked
// for one slot tests one handle; and the name a program built for some slots
// goes by (bindings::ReadBackProgram), from which the slots are had again.
//
// The pixel shaders are written here, not a title's: one 2D fetch of slot 0
// into r0, and r0 to the colour; and the same with a fetch of slot 1 after
// the first.
#include "bindings.h"
#include "pwl_gamma.h"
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

    // alloc colours; exec_end 1, 2 (a fetch, then an ALU);
    // tfetch r0.xyzw, r0, tf0 2d; max export0.xyzw, r0, r0.
    const uint32_t kProgram[9] = {
        0x00000000, 0x2001C400, 0x20000001,
        0x38080001, 0x1F1FF688, 0x00004000,
        0xC80F8000, 0x00000000, 0xE2000000,
    };
    // alloc colours; exec_end 1, 3 (two fetches, then an ALU);
    // tfetch r0.xyzw, r0, tf0 2d; tfetch r0.xyzw, r0, tf1 2d; max export0.xyzw, r0, r0.
    const uint32_t kTwoFetches[12] = {
        0x00000000, 0x3001C400, 0x20000005,
        0x38080001, 0x1F1FF688, 0x00004000,
        0x38180001, 0x1F1FF688, 0x00004000,
        0xC80F8000, 0x00000000, 0xE2000000,
    };

    shader::Translation Translate(const uint32_t* program, size_t words, uint32_t readBack)
    {
        return shader::Translate(shader::Type::Pixel, program, words, false, shader::PixelRecord::Subgroup,
                                 shader::PixelConstants::Arena, shader::VertexOrder::Guest,
                                 shader::VertexArena::Storage, shader::PixelArena::Storage, readBack);
    }

    // How many handles a module tests for the bit, and how many samples it takes.
    void Count(const std::vector<uint32_t>& spirv, uint32_t& tests, uint32_t& samples)
    {
        tests = samples = 0;
        std::vector<uint32_t> bit;   // the ids of the constant kHandlePiecewise
        for (int pass = 0; pass < 2; pass++)
            for (size_t at = 5; at < spirv.size();)
            {
                const uint32_t count = spirv[at] >> 16, op = spirv[at] & 0xFFFF;
                if (!count || at + count > spirv.size()) { tests = samples = UINT32_MAX; return; }
                if (!pass && op == 43 && count == 4 && spirv[at + 3] == vk::bindings::kHandlePiecewise)
                    bit.push_back(spirv[at + 2]);
                if (pass && op == 199)
                    for (uint32_t id : bit) tests += spirv[at + 4] == id;
                if (pass && (op == 87 || op == 88)) samples++;
                at += count;
            }
    }

    // SPIR-V's numbers for the instructions the block is made of.
    enum : uint32_t
    {
        kConstant = 43, kVectorShuffle = 79, kCompositeConstruct = 80, kCompositeExtract = 81,
        kImageSampleImplicitLod = 87, kImageSampleExplicitLod = 88, kFSub = 131, kFMul = 133,
        kVectorTimesScalar = 142, kSelect = 169, kINotEqual = 171, kFOrdGreaterThanEqual = 190,
        kBitwiseAnd = 199,
    };

    struct Instruction { uint32_t op; std::vector<uint32_t> words; };   // words[1] is the result's id

    using Value = std::vector<uint32_t>;   // a component's bits each

    float AsFloat(uint32_t bits) { float f; std::memcpy(&f, &bits, 4); return f; }
    uint32_t AsBits(float f) { uint32_t bits; std::memcpy(&bits, &f, 4); return bits; }

    struct Machine
    {
        std::map<uint32_t, Instruction> byId;
        std::map<uint32_t, Value> given;   // the texel, the handle
        bool unknown = false;

        Value Of(uint32_t id)
        {
            if (const auto found = given.find(id); found != given.end()) return found->second;
            const auto at = byId.find(id);
            if (at == byId.end()) { unknown = true; return { 0 }; }
            const Instruction& i = at->second;
            const auto operand = [&](size_t n) { return Of(i.words[n]); };
            const auto each = [&](const Value& a, const Value& b, auto&& f) {
                Value out(a.size());
                for (size_t c = 0; c < a.size(); c++) out[c] = f(a[c], b[b.size() == 1 ? 0 : c]);
                return out;
            };
            switch (i.op)
            {
            case kConstant: return { i.words[2] };
            case kCompositeConstruct:
            {
                Value out;
                for (size_t n = 2; n < i.words.size(); n++)
                    for (uint32_t bits : operand(n)) out.push_back(bits);
                return out;
            }
            case kCompositeExtract: return { operand(2)[i.words[3]] };
            case kVectorShuffle:
            {
                Value both = operand(2), second = operand(3), out;
                both.insert(both.end(), second.begin(), second.end());
                for (size_t n = 4; n < i.words.size(); n++) out.push_back(both[i.words[n]]);
                return out;
            }
            case kVectorTimesScalar:
            case kFMul:
                return each(operand(2), operand(3), [](uint32_t a, uint32_t b) { return AsBits(AsFloat(a) * AsFloat(b)); });
            case kFSub:
                return each(operand(2), operand(3), [](uint32_t a, uint32_t b) { return AsBits(AsFloat(a) - AsFloat(b)); });
            case kFOrdGreaterThanEqual:
                return each(operand(2), operand(3), [](uint32_t a, uint32_t b) { return uint32_t(AsFloat(a) >= AsFloat(b)); });
            case kBitwiseAnd:
                return each(operand(2), operand(3), [](uint32_t a, uint32_t b) { return a & b; });
            case kINotEqual:
                return each(operand(2), operand(3), [](uint32_t a, uint32_t b) { return uint32_t(a != b); });
            case kSelect:
            {
                const Value condition = operand(2), yes = operand(3), no = operand(4);
                Value out(yes.size());
                for (size_t c = 0; c < yes.size(); c++)
                    out[c] = condition[condition.size() == 1 ? 0 : c] ? yes[c] : no[c];
                return out;
            }
            default: unknown = true; return { 0 };
            }
        }
    };
}

int main()
{
    namespace bindings = vk::bindings;
    namespace pwl = vk::pwl;

    // Which fetch has the bit: a resolve's colour copy with an sRGB twin,
    // fetched with `gamma` signs, where the title has the switch. Nothing
    // else of the 32.
    for (int bits = 0; bits < 32; bits++)
    {
        const bool on = bits & 1, gammaSigns = bits & 2, twin = bits & 4, depth = bits & 8, volume = bits & 16;
        Check(bindings::PiecewiseReadBack(on, gammaSigns, twin, depth, volume) ==
                  (on && gammaSigns && twin && !depth && !volume),
              "which fetch is read back through the curve, case " + std::to_string(bits));
    }

    // The name of a program built to undo the curve in some slots: its
    // microcode's hash and the slots, either of which the other gives back.
    for (uint64_t hash : { 0ull, 0x9E3779B97F4A7C15ull, 0xFFFFFFFFFFFFFFF0ull })
        for (uint32_t slots : { 0u, 1u, 0x8000u, 0x80000001u, 0xFFFFFFFFu })
        {
            uint32_t back = 1234;
            Check(bindings::ReadBackSlots(bindings::ReadBackProgram(hash, slots), hash, back) && back == slots,
                  "a program's name gives its slots back");
            Check((bindings::ReadBackProgram(hash, slots) == hash) == !slots, "only the title's own program has its hash for a name");
        }
    uint32_t none = 0;
    Check(!bindings::ReadBackSlots(0x1000, 0x1001, none), "a name below the hash is not of that microcode");
    Check(!bindings::ReadBackSlots(0x100000000ull + 7, 7, none), "nor one further above it than the slots reach");

    // Asked for no slot, or for one it does not sample, a program has nothing
    // of the read-back: no handle tested, and the same module either way.
    uint32_t tests = 0, samples = 0;
    const shader::Translation plain = Translate(kProgram, std::size(kProgram), 0);
    Check(plain.ok, "the pixel shader translates: " + plain.error);
    if (!plain.ok) return 1;
    Count(plain.spirv, tests, samples);
    Check(tests == 0 && samples == 1 && plain.readBack == 0, "a program asked for no slot tests no handle for the bit");
    Check(plain.spirv == shader::Translate(shader::Type::Pixel, kProgram, std::size(kProgram)).spirv,
          "which is the program as it is translated unasked");
    const shader::Translation unsampled = Translate(kProgram, std::size(kProgram), 0xFFFFFFFEu);
    Check(unsampled.ok && unsampled.readBack == 0 && unsampled.spirv == plain.spirv,
          "slots a program does not sample change nothing of it");
    // Two fetches: only the fetch of a slot asked for tests its handle.
    for (uint32_t slots = 0; slots < 4; slots++)
    {
        const shader::Translation two = Translate(kTwoFetches, std::size(kTwoFetches), slots);
        Check(two.ok, "the pixel shader with two fetches translates: " + two.error);
        if (!two.ok) return 1;
        Count(two.spirv, tests, samples);
        Check(samples == 2 && two.textureMask == 3 && two.readBack == slots &&
                  tests == uint32_t((slots & 1) + (slots >> 1)),
              "two fetches, slots " + std::to_string(slots) + ": a handle is tested for each slot asked for and no other");
    }
    // A vertex program is never given the bit and has nothing for it.
    const shader::Translation vertex = shader::Translate(shader::Type::Vertex, kProgram, std::size(kProgram), false,
                                                         shader::PixelRecord::Subgroup, shader::PixelConstants::Arena,
                                                         shader::VertexOrder::Guest, shader::VertexArena::Storage,
                                                         shader::PixelArena::Storage, 1);
    Check(vertex.readBack == 0, "a vertex program undoes the curve in no slot");

    const shader::Translation translated = Translate(kProgram, std::size(kProgram), 1);
    Check(translated.ok && translated.readBack == 1, "the pixel shader translates for slot 0: " + translated.error);
    if (!translated.ok) return 1;

    Machine machine;
    std::vector<Instruction> all;
    for (size_t at = 5; at < translated.spirv.size();)
    {
        const uint32_t count = translated.spirv[at] >> 16;
        if (!count || at + count > translated.spirv.size()) { Check(false, "the module's instructions are whole"); return 1; }
        Instruction i{ translated.spirv[at] & 0xFFFF, { translated.spirv.begin() + at + 1, translated.spirv.begin() + at + count } };
        all.push_back(i);
        // The ones with a type and a result.
        switch (i.op)
        {
        case kConstant: case kVectorShuffle: case kCompositeConstruct: case kCompositeExtract:
        case kImageSampleImplicitLod: case kImageSampleExplicitLod: case kFSub: case kFMul:
        case kVectorTimesScalar: case kSelect: case kINotEqual: case kFOrdGreaterThanEqual: case kBitwiseAnd:
            machine.byId[i.words[1]] = i;
        }
        at += count;
    }
    const auto isConstant = [&](uint32_t id, uint32_t value) {
        const auto at = machine.byId.find(id);
        return at != machine.byId.end() && at->second.op == kConstant && at->second.words[2] == value;
    };

    // The fetch, and the handle's test for the bit.
    uint32_t texel = 0, handle = 0;
    tests = samples = 0;
    for (const Instruction& i : all)
    {
        if (i.op == kImageSampleImplicitLod || i.op == kImageSampleExplicitLod) { texel = i.words[1]; samples++; }
        if (i.op == kBitwiseAnd && isConstant(i.words[3], bindings::kHandlePiecewise)) { handle = i.words[2]; tests++; }
    }
    Check(samples == 1, "one fetch, one sample");
    Check(tests == 1, "the handle is tested for the bit once a fetch");

    // What the fetch's value is from there on: three components of a
    // choice, and the sample's own fourth.
    uint32_t result = 0;
    for (const Instruction& i : all)
    {
        if (i.op != kCompositeConstruct || i.words.size() != 6) continue;
        bool is = true;
        for (uint32_t c = 0; c < 4 && is; c++)
        {
            const auto part = machine.byId.find(i.words[2 + c]);
            is = part != machine.byId.end() && part->second.op == kCompositeExtract && part->second.words[3] == c &&
                 (c == 3 ? part->second.words[2] == texel
                         : machine.byId.count(part->second.words[2]) && machine.byId[part->second.words[2]].op == kSelect);
        }
        if (is) result = i.words[1];
    }
    Check(result && handle, "the fetch's value is a choice by the handle's bit");
    if (!result || !handle) return 1;

    const auto run = [&](const float texelValue[4], uint32_t handleBits) {
        machine.given[texel] = { AsBits(texelValue[0]), AsBits(texelValue[1]), AsBits(texelValue[2]), AsBits(texelValue[3]) };
        machine.given[handle] = { handleBits };
        return machine.Of(result);
    };

    // The bit clear: whatever the sampler gave, bit for bit. Every 8-bit
    // value, and what a float or a signed format can hold beside them.
    const uint32_t clear[] = { 0u, 0x0001002Au, 0x7FFFFFFFu, (bindings::kSamplerCount - 1) << bindings::kHandleImageBits | 0xFFFF };
    std::vector<float> values;
    for (int stored = 0; stored < 256; stored++) values.push_back(float(stored) / 255.0f);
    for (float odd : { -1.0f, -0.0f, 1e-40f, 0.2499999f, 1.5f, 65504.0f, -3.25f, INFINITY, -INFINITY,
                       AsFloat(0x7FC00001u), AsFloat(0xFFC12345u) })
        values.push_back(odd);
    for (uint32_t handleBits : clear)
        for (size_t n = 0; n < values.size(); n++)
        {
            const float in[4] = { values[n], values[(n * 7 + 3) % values.size()], values[(n * 13 + 5) % values.size()],
                                  values[(n * 29 + 11) % values.size()] };
            const Value out = run(in, handleBits);
            bool same = out.size() == 4;
            for (size_t c = 0; c < 4 && same; c++) same = out[c] == AsBits(in[c]);
            Check(same, "bit clear: texel " + std::to_string(n) + " comes out as it went in");
        }

    // The bit set: the console's curve on the colour, the alpha as it was.
    for (uint32_t handleBits : { bindings::kHandlePiecewise, bindings::kHandlePiecewise | 0x0001002Au })
        for (int stored = 0; stored < 256; stored++)
        {
            const float in[4] = { float(stored) / 255.0f, float(255 - stored) / 255.0f, float((stored * 37) & 255) / 255.0f,
                                  float(stored) / 255.0f };
            const Value out = run(in, handleBits);
            bool right = out.size() == 4 && out[3] == AsBits(in[3]);
            for (size_t c = 0; c < 3 && right; c++)
                right = std::fabs(AsFloat(out[c]) - pwl::Linear(in[c])) <= 1e-6f;
            Check(right, "bit set: stored " + std::to_string(stored) + " comes out linear, its alpha untouched");
        }
    Check(!machine.unknown, "every instruction between the sample and its value is one this test runs");

    if (g_failures) return 1;
    std::printf("pwl read-back shader: ok\n");
    return 0;
}
