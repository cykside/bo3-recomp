// A predicated instruction whose predicate fails is not run by the console, so
// a scalar setp in it leaves the predicate as it was. The translator runs
// every instruction and suppresses its writes instead, and the predicate is
// one of them: Call of Duty 4's sun shadow sets it with a setp_ne inside the
// predicated half that reads the far cascade, and stored regardless it sent
// the near cascade's pixels through the far one's blend (Blackout's white
// bushes and rocks, cod4-recomp #2).
//
// The pixel shaders are written here, not a title's:
//     setp_inv r0.w, r0.wwww
//     setp_ne r7._, r1.yyyy            with and without (p)
//     max export0.xyzw, r0, r0
// Unpredicated, the setp_ne's comparison is stored to the predicate as it is.
// Predicated, what is stored is the comparison where the predicate held and
// the predicate itself where it did not.
#include "shader_translator.h"

#include <cstdint>
#include <cstdio>
#include <iterator>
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

    // alloc colours; exec_end 1, 3 (three ALUs).
    constexpr uint32_t kAlloc[3] = { 0x00000000, 0x3001C400, 0x20000000 };
    constexpr uint32_t kSetpInv[3] = { 0x7C800007, 0x0000001B, 0xE2070700 };
    constexpr uint32_t kSetpNe[3] = { 0x70000707, 0x000000B1, 0xE2000001 };
    constexpr uint32_t kPredicated = 0x18000000;   // (p): bit 28, on the predicate set: bit 27
    constexpr uint32_t kExport[3] = { 0xC80F8000, 0x00000000, 0xE2000000 };

    std::vector<uint32_t> Program(bool predicated)
    {
        std::vector<uint32_t> words(std::begin(kAlloc), std::end(kAlloc));
        words.insert(words.end(), std::begin(kSetpInv), std::end(kSetpInv));
        words.insert(words.end(), { kSetpNe[0], kSetpNe[1] | (predicated ? kPredicated : 0), kSetpNe[2] });
        words.insert(words.end(), std::begin(kExport), std::end(kExport));
        return words;
    }

    enum : uint32_t { kOpLoad = 61, kOpStore = 62, kOpSelect = 169, kOpFOrdNotEqual = 182, kOpFUnordNotEqual = 183 };

    struct Instruction { uint32_t op = 0; std::vector<uint32_t> words; };   // words[1] is the result's id

    // What a module stores: the comparison of the setp_ne as it is, and the
    // comparison under the pointer's own value (select(load p, comparison, load p)).
    struct Stores { uint32_t plain = 0, kept = 0; bool valid = false; };

    Stores Read(const std::vector<uint32_t>& spirv)
    {
        Stores out;
        std::map<uint32_t, Instruction> byId;
        std::vector<Instruction> stores;
        if (spirv.size() < 5 || spirv[0] != 0x07230203) return out;
        for (size_t at = 5; at < spirv.size();)
        {
            const uint32_t count = spirv[at] >> 16, op = spirv[at] & 0xFFFF;
            if (!count || at + count > spirv.size()) return out;
            Instruction i{ op, { spirv.begin() + at + 1, spirv.begin() + at + count } };
            if (op == kOpStore) stores.push_back(i);
            else if ((op == kOpLoad || op == kOpSelect || op == kOpFOrdNotEqual || op == kOpFUnordNotEqual) &&
                     i.words.size() >= 2)
                byId[i.words[1]] = i;
            at += count;
        }
        const auto is = [&](uint32_t id, uint32_t op) {
            const auto found = byId.find(id);
            return found != byId.end() && found->second.op == op;
        };
        const auto comparison = [&](uint32_t id) { return is(id, kOpFOrdNotEqual) || is(id, kOpFUnordNotEqual); };
        const auto loadOf = [&](uint32_t id, uint32_t pointer) {
            return is(id, kOpLoad) && byId[id].words[2] == pointer;
        };
        for (const Instruction& store : stores)
        {
            const uint32_t pointer = store.words[0], value = store.words[1];
            if (comparison(value)) out.plain++;
            if (!is(value, kOpSelect)) continue;
            const Instruction& select = byId[value];
            if (loadOf(select.words[2], pointer) && comparison(select.words[3]) && loadOf(select.words[4], pointer))
                out.kept++;
        }
        out.valid = true;
        return out;
    }
}

int main()
{
    const std::vector<uint32_t> plain = Program(false), predicated = Program(true);
    const shader::Translation a = shader::Translate(shader::Type::Pixel, plain.data(), plain.size());
    const shader::Translation b = shader::Translate(shader::Type::Pixel, predicated.data(), predicated.size());
    Check(a.ok, "the program with an unpredicated setp_ne translates: " + a.error);
    Check(b.ok, "the program with a predicated setp_ne translates: " + b.error);

    const Stores unconditional = Read(a.spirv), conditional = Read(b.spirv);
    Check(unconditional.valid && conditional.valid, "both modules are read");
    Check(unconditional.plain == 1 && unconditional.kept == 0,
          "an unpredicated setp_ne stores its comparison to the predicate as it is");
    Check(conditional.plain == 0 && conditional.kept == 1,
          "a predicated setp_ne stores its comparison where the predicate held and the predicate where it did not");

    if (g_failures) { std::printf("%d failures\n", g_failures); return 1; }
    std::printf("predicated setp: ok\n");
    return 0;
}
