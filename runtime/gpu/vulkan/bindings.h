#pragma once
// The interface every translated shader is built against. The translator
// declares its resources here, the pipeline layout is made from the same
// numbers, and the renderer fills them -- so one layout serves every shader
// and nothing is reflected at bind time.
//
// Nothing in it changes from one draw to the next but where the draw's record
// is (kRecord*): both sets are bound once a command buffer, and the layout has
// no push constants. Per draw, the driver is handed a pipeline when it changes,
// the dynamic state that changed, and the draw itself -- or nothing at all,
// when the draw goes into the hardware draw before it (kTableWords). A push
// constant range written at every draw was a third of the recorder thread's
// time in RADV, which re-reads every bound shader's description to place the
// values; a texture set bound at every draw was another tenth.
#include <cstdint>

namespace vk::bindings
{
    // Five blocks of constants, each copied from the register file into the
    // frame arena (set 2) and found there by the dword offset the draw's
    // record holds for it (kRecordOffsets). Set 0 has nothing in it.
    constexpr uint32_t kConstantSet = 0;
    constexpr uint32_t kVertexFloats = 0;     // the vertex program's constant table: for each
                                              // of its window's 16 blocks of 16 vec4, the vec4
                                              // index of the block's copy in the arena
                                              // (kArenaFloats)
    constexpr uint32_t kFetchConstants = 1;   // 96 vertex fetch constants, two dwords
                                              // each, padded to a uvec4
    constexpr uint32_t kBoolConstants = 2;    // 256 bits as 8 dwords
    constexpr uint32_t kLoopConstants = 3;    // 32 dwords
    constexpr uint32_t kPixelFloats = 4;      // 256 vec4 from SQ_PS_CONST's base
    constexpr uint32_t kConstantBlocks = 5;
    constexpr uint32_t kFloatConstants = 256;
    constexpr uint32_t kConstantFileBlocks = 32;  // 512 vec4, 16 a block
    constexpr uint32_t kConstantTableWords = kFloatConstants / 16;
    constexpr uint32_t kFetchSlots = 96;

    // Set 1: every texture the cache holds, and every sampler. One array of
    // sampled images, indexed by the texture's place in it, and one of
    // samplers; the draw's record says, for each fetch slot, which image and
    // which sampler (kRecordTextures). A shader declares the image array once
    // for each kind it samples a slot as -- 2D, a cube map, a volume -- all at
    // the same binding: Vulkan lets variables share a binding when each is of
    // a type its descriptor type allows, and a sampled image's descriptor is
    // the same whatever its view's kind. An element is only read as the kind
    // its view was made as: elements 0 to 2 are 1x1 stand-ins, one of each
    // kind in its number's place, for a slot with nothing bound or with a
    // texture of another kind, and every other element holds one texture. An
    // entry is written once, when the texture is made, and the set stays
    // bound.
    constexpr uint32_t kTextureSet = 1;
    constexpr uint32_t kTextureSlots = 32;
    constexpr uint32_t kImages = 0, kSamplers = 1;
    constexpr uint32_t kImageKinds = 3;          // 2D, cube, volume: the stand-ins
    constexpr uint32_t kImageCount = 65536;
    constexpr uint32_t kSamplerCount = 4096;
    // A slot's word in the record: the image's index, then the sampler's.
    constexpr uint32_t kHandleImageBits = 16;
    // Its top bit, in a pixel's slot: what is sampled is a resolve's copy
    // that the fetch constant asks to have linearised, and the program undoes
    // the console's piecewise gamma itself (kPiecewiseReadBack). The
    // sampler's index ends below it. Only a program built to look for it in
    // that slot is given it (ReadBackProgram).
    constexpr uint32_t kHandlePiecewise = 1u << 31;
    // A surface a title draws as 8_8_8_8_GAMMA holds the console's
    // piecewise-linear curve (the pixel shader writes it), and the title reads
    // its copy back through a fetch that says `gamma`, which the console
    // undoes with the same curve: what comes back is what was drawn. Read
    // through an sRGB view instead, the dark half comes back darker -- a
    // linear 0.01 as 0.003, 0.05 as 0.033, 0.25 as 0.21 -- at every such hop.
    // With this on the copy is sampled as it is stored and the program undoes
    // the curve (pwl_gamma.h). Off, a title reads its copies through the sRGB
    // view.
    //
    // On for Modern Warfare 2 and 3, whose glow is blurred through such
    // copies, a quarter the scene's size and nearly all of them dark: the two
    // blur passes read back 0.93 and 0.82 of the light that was drawn, and the
    // glow's soft edge, which is its dark values, a third (docs/rendering.md).
    // Off for Call of Duty 4 and Advanced Warfare, which bind no such copy
    // (a campaign level of each), and for the titles nobody has looked at.
#if defined(COD4_TITLE) || defined(AW_TITLE) || defined(BO3_TITLE) || defined(WAW_TITLE)
    constexpr bool kPiecewiseReadBack = false;
#else
    constexpr bool kPiecewiseReadBack = true;
#endif
    // Which fetch is read back so: what is bound is a resolve's colour copy
    // that has an sRGB twin (an 8-bit one; not its depth, not its volume)
    // and the fetch constant's signs say `gamma`. Its slot's handle has
    // kHandlePiecewise once the pixel program undoes the curve in that slot
    // (ReadBackProgram); until then, and for every vertex program, it is
    // bound through the sRGB view. Every other fetch -- a texture of the
    // title's, a copy fetched as it is stored, a float or 2_10_10_10 copy --
    // has the bit clear, and the program's texel is then the sampler's, bit
    // for bit (tests/pwl_readback_shader_test.cpp).
    constexpr bool PiecewiseReadBack(bool on, bool gammaSigns, bool srgbTwin, bool depth, bool volume)
    {
        return on && gammaSigns && srgbTwin && !depth && !volume;
    }
    // The curve is undone only by the pixel programs that read such a copy,
    // in the slots they read it in: a handful of a title's hundreds (the
    // glow's passes), where the instructions after every fetch of every
    // program were a tenth more of an Adreno 740's time a frame in Modern
    // Warfare 2 and half as long again to compile. Which those are is not in
    // the microcode: a draw that binds such a copy where its program does
    // not undo the curve says so (the renderer's NoteReadBack), and the
    // program is built again to undo it in those slots
    // (shader::Translation::readBack) and drawn with from then on. That one
    // goes by the name here, the microcode's hash and the slots, wherever a
    // shader is named: the pipelines' keys, and the shader cache, whose
    // entry holds the microcode, so the next run has the slots from the name.
    constexpr uint64_t ReadBackProgram(uint64_t hash, uint32_t slots) { return hash + slots; }
    // The slots in `name`, which is of the microcode hashing to `hash`: none
    // for the program as the title loads it. False when it is not a name of
    // that microcode at all.
    constexpr bool ReadBackSlots(uint64_t name, uint64_t hash, uint32_t& slots)
    {
        const uint64_t over = name - hash;
        slots = uint32_t(over);
        return over >> 32 == 0;
    }
    // A pixel program built without the alpha test (shader::Translate's
    // `untested`), which a device that is given them draws with where the
    // test is off: the name of the program with the test, changed in bits
    // no count of slots reaches, so neither is taken for the other.
    constexpr uint64_t UntestedProgram(uint64_t name) { return name ^ 0x554E'5445'0000'0000ull; }

    // Set 2: the frame arena as an array of dwords, where the constant blocks
    // are, and what the draw's vertex fetches read: a vertex fetch constant
    // holds a guest physical address; the renderer copies what the draw reads
    // into the arena and rewrites the constant to point at the copy. The
    // draw tables are there too, and the indices, which the GPU reads as the
    // index buffer.
    constexpr uint32_t kArenaSet = 2;
    constexpr uint32_t kArenaBinding = 0;
    // The same buffer as vec4, for the float constants.
    constexpr uint32_t kArenaFloats = 1;
    // On a device whose pixel shaders take their float constants as a uniform
    // block (shader::PixelConstants::Uniform): 256 vec4 of the same buffer, at
    // the dynamic offset of the draw's pixel constants. The one thing bound
    // again within a command buffer, when a draw's differ from the last's.
    constexpr uint32_t kPixelConstants = 2;
    // On a device whose shaders read the arena as texels
    // (shader::VertexArena::Texels, shader::PixelArena::Texels): the slot's
    // share twice more, as uniform texel buffers of four floats a texel and
    // of four dwords a texel.
    constexpr uint32_t kArenaTexels = 3;
    constexpr uint32_t kArenaTexelWords = 4;

    // A draw table: what a hardware draw names as its base vertex
    // (vertexOffset, or firstVertex for a draw without indices), as a dword
    // offset into the arena. The GPU's cost is per hardware draw whatever its
    // size, so the title's draws that follow one another with the same state
    // are made as one, and the table is how each vertex of it still finds
    // its own draw: an entry is { where the draw's record is, a guest index },
    // and an index in the index buffer is
    //
    //     (entry << kTableIndexBits) + (the guest's index - the entry's guest index)
    //
    // always 32 bits wide. The vertex stage takes the base vertex away from
    // the vertex index, which leaves that; the high bits pick the entry, the
    // low bits added to the entry's guest index are the index the title's
    // draw named. A draw whose indices span more than 2^kTableIndexBits
    // vertices has an entry for each 2^kTableIndexBits of them, one after
    // the other, and its indices carry on into them by themselves. A draw
    // without indices has entries of its own and names the first as its
    // first vertex, so its vertices count up through them the same way.
    constexpr uint32_t kTableWords = 2;
    // Where the vertex shaders read the arena as texels
    // (shader::VertexArena::Texels) an entry is two texels of four dwords,
    // at a multiple of four: the same two words, and kHeaderWords more that
    // hold what the draw's vertex program would otherwise load through the
    // record -- the first dword of a vertex fetch constant, or the place of
    // a block of its float constants (kHeaderBlock and the block), in the
    // order the program gives (Translation::vertexHeader). A vertex then has
    // everything it loads next from one fetch of its entry instead of from
    // loads that wait on loads.
    constexpr uint32_t kTableTexelWords = 8;
    constexpr uint32_t kHeaderWords = kTableTexelWords - kTableWords;
    constexpr uint32_t kHeaderBlock = 0x80;
    constexpr uint32_t kTableIndexBits = 16;

    // A draw's record: what is register state rather than shader state, in
    // the arena, at the dword its draw table entries hold. The vertex stage
    // hands it to the pixel stage as a flat value (location kRecordLocation).
    // One hardware draw is many records, so the vertex stage indexes its
    // texture arrays NonUniform; the pixel stage takes one record at a time
    // across the wave (a loop over the records it holds, docs/shaders.md), so
    // its record and texture handles are uniform within each pass of it --
    // or, on a device without subgroup ballot there, reads each pixel's own
    // and indexes NonUniform too (shader::PixelRecord).
    // The base vertex rather than the first instance, because a run of draws
    // without indices made with one vkCmdDrawMultiEXT shares its first
    // instance and not its first vertices.
    //
    // { uint x5 } the dword offset of each constant block, in the order above.
    constexpr uint32_t kRecordOffsets = 0;
    // Vertex: { float2 scale, float2 offset }, window coordinates to clip space
    // for a program drawn with the viewport transform off. At a multiple of
    // four words, three unused before it: a record starts at a vec4 of the
    // arena, and every vertex loads these as one.
    constexpr uint32_t kRecordNdc = 8;
    // Pixel: { uint alpha function, float alpha reference, float colour scale,
    //          uint the target is the gamma form }. At a multiple of four
    // words too: where the pixel shaders read the arena as texels
    // (shader::PixelArena::Texels) a pixel fetches the four as one.
    constexpr uint32_t kRecordPixel = 12;
    // Both, read only by shaders built for render targets larger than the
    // title's (MW2_SCALE, MW2_SHADOW_SCALE): { uint frame copies, uint shadow
    // copies, float frame factor, float shadow factor }. A bit per texture
    // slot bound to a resolve's copy, whose image is a whole number of times
    // the size the title gave it -- the frame's scale, or the shadow maps' --
    // and the reciprocal of each scale.
    constexpr uint32_t kRecordScaled = 16;
    // Pixel: a word per fetch slot, up to the highest the pixel shader
    // samples (kHandleImageBits).
    constexpr uint32_t kRecordTextures = 20;
    // Vertex: the same for the vertex shader's slots, present only when it
    // samples any. A stage's own, because the two may declare one slot as
    // different kinds, and an element of set 1 is read as one kind only.
    constexpr uint32_t kRecordVertexTextures = kRecordTextures + kTextureSlots;
    constexpr uint32_t kRecordWords = kRecordVertexTextures + kTextureSlots;
    // Where the pixel shaders read the arena as texels
    // (shader::PixelArena::Texels) the pixel shader's slots are texels of
    // four dwords instead, from the same word on: one for each slot it
    // samples, in the slots' order, and a second after it for a slot it
    // samples as a volume. The first is
    //
    //     { the slot's word as above,
    //       the fetch constant's LOD bias as a float, in whose low
    //       kTexelExponentBits (nought in any bias: it is a whole number of
    //       32nds under 16) is the constant's exponent adjust plus
    //       kTexelExponentBias,
    //       float2 one over the width and the height of level 0 as the
    //       title sized it }
    //
    // and the second starts with one over the depth. A pixel then has all
    // it needs to sample a slot from one fetch, where it loaded the word,
    // two dwords of the fetch constant and asked the image its size. The
    // vertex shader's words come after the most texels there can be.
    constexpr uint32_t kRecordPixelTexels = kRecordTextures;
    constexpr uint32_t kTexelExponentBits = 6;
    constexpr uint32_t kTexelExponentBias = 32;
    constexpr uint32_t kRecordTexelVertexTextures = kRecordPixelTexels + 2 * 4 * kTextureSlots;
    constexpr uint32_t kRecordMostWords = kRecordTexelVertexTextures + kTextureSlots;
    // After the title's sixteen interpolators.
    constexpr uint32_t kRecordLocation = 16;
}
