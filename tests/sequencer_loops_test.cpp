// A program whose only loops are the sequencer's own (loop_start ... loop_end)
// is translated to a structured loop, not to the dispatcher's loop over a
// switch on the program counter: a Mali's compiler took 87 to 114 s over the
// dispatcher for a pixel program of three such loops (Call of Duty 4's water
// in The Bog, on a K56's Mali-G57), and every pipeline after it waited behind
// that one creation. A loop_start that is a repeat keeps the dispatcher.
//
// The pixel shader is written here, not a title's: alloc colours;
// loop_start 0; exec 3 (max r0, r0, r0); loop_end 0; exec_end 4
// (max export0, r0, r0).
#include "shader_translator.h"

#include <cstdint>
#include <cstdio>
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

    struct Cf { uint32_t word0, word1; };

    // Two control flow instructions in three words (UnpackControlFlow).
    void Pack(const Cf& first, const Cf& second, uint32_t* out)
    {
        out[0] = first.word0;
        out[1] = (first.word1 & 0xFFFF) | (second.word0 << 16);
        out[2] = (second.word0 >> 16) | (second.word1 << 16);
    }

    std::vector<uint32_t> Program(bool repeat)
    {
        const Cf flow[6] = {
            { 0x00000000, 0xC400 },                          // alloc colours
            { 0x00000004 | (repeat ? 1u << 13 : 0u), 0x7000 }, // loop_start 0, skipped to 4
            { 0x00001003, 0x1000 },                          // exec 3, one ALU
            { 0x00000002, 0x8000 },                          // loop_end 0, round again to 2
            { 0x00001004, 0x2000 },                          // exec_end 4, one ALU
            { 0x00000000, 0x0000 },                          // nop
        };
        std::vector<uint32_t> words(15);
        for (uint32_t pair = 0; pair < 3; pair++) Pack(flow[pair * 2], flow[pair * 2 + 1], &words[pair * 3]);
        const uint32_t body[3] = { 0xC80F0000, 0x00000000, 0xE2000000 };     // max r0.xyzw, r0, r0
        const uint32_t exported[3] = { 0xC80F8000, 0x00000000, 0xE2000000 }; // max export0.xyzw, r0, r0
        for (uint32_t n = 0; n < 3; n++) words[9 + n] = body[n], words[12 + n] = exported[n];
        return words;
    }

    uint32_t Count(const std::vector<uint32_t>& spirv, uint32_t opcode)
    {
        uint32_t found = 0;
        for (size_t at = 5; at < spirv.size() && (spirv[at] >> 16); at += spirv[at] >> 16)
            if ((spirv[at] & 0xFFFF) == opcode) found++;
        return found;
    }
}

int main()
{
    constexpr uint32_t kOpLoopMerge = 246, kOpSwitch = 251;
    for (const bool repeat : { false, true })
        for (const shader::PixelRecord record : { shader::PixelRecord::Pixel, shader::PixelRecord::Subgroup })
        {
            const std::vector<uint32_t> words = Program(repeat);
            const shader::Translation result =
                shader::Translate(shader::Type::Pixel, words.data(), words.size(), false, record);
            // A record a subgroup runs the program in a loop of its own.
            const bool pixel = record == shader::PixelRecord::Pixel;
            const std::string name = std::string(repeat ? "a repeat loop" : "a loop") +
                                     (pixel ? ", a record a pixel (a Mali's)" : ", a record a subgroup");
            Check(result.ok, name + ": translates (" + result.error + ")");
            if (!result.ok) continue;
            if (!repeat)
            {
                Check(Count(result.spirv, kOpSwitch) == 0, name + ": no dispatcher's switch");
                Check(Count(result.spirv, kOpLoopMerge) == (pixel ? 1u : 2u), name + ": one structured loop");
            }
            else
                Check(Count(result.spirv, kOpSwitch) == 1, name + ": the dispatcher's switch");
        }
    if (g_failures) return 1;
    std::printf("sequencer loops: structured, a repeat through the dispatcher\n");
    return 0;
}
