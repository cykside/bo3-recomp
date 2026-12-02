// What a draw that binds another pipeline sets again of the dynamic state
// (runtime/gpu/vulkan/bind_state.h): on a Mali the tests, the stencil
// reference and masks, culling and the depth bias, so that a driver that does
// not keep them across a bind -- the Mali-G57's on the Skyth K56 -- draws with
// the title's; elsewhere nothing more than before. Black Ops III's world on
// the K56 is the case: drawn where the weapon's stencil bit is clear, it was
// drawn nowhere.
#include "bind_state.h"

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

    // State::Bound's members that the rule reads and writes, and the
    // RB_STENCILREFMASK the renderer last sent, as DrawInSlot keeps it.
    struct Bound
    {
        uint64_t pipeline = 0;
        bool viewportValid = false, scissorValid = false, recordValid = false;
        bool depthBiasValid = false, stencilValid = false, facesValid = false, depthTestsValid = false;
        uint32_t stencil = 0;
    };

    // A command buffer as a driver holds it: the stencil reference and masks
    // the next draw is tested with. One that does not keep them across a
    // bind leaves them undefined there.
    constexpr uint32_t kUndefined = 0xFFFFFFFF;
    struct Driver
    {
        bool keepsAcrossBind = true;
        uint32_t stencil = kUndefined;
        uint32_t binds = 0, stencilSets = 0;
        void Bind() { binds++; if (!keepsAcrossBind) stencil = kUndefined; }
        void SetStencil(uint32_t value) { stencilSets++; stencil = value; }
    };

    struct Draw
    {
        uint64_t pipeline;
        uint32_t stencil;   // the title's RB_STENCILREFMASK
        const char* what;
    };

    // Black Ops III's scene, in the order the K56 drew it: the weapon's depth
    // prepass writes 0x80 (ref 0x80, mask 0x80, write mask 0x80) with the
    // depth-only pipeline of its vertex program, which the world's prepass
    // shares (ref 0, mask 0x80, EQUAL); the world's colour draws bind their
    // own pipelines with the same stencil state.
    const std::vector<Draw> kScene = {
        { 1, 0x00808080, "the weapon's prepass" },
        { 1, 0x00008000, "the world's prepass" },
        { 2, 0x00008000, "the ground" },
        { 3, 0x00008000, "a wall" },
        { 3, 0x00008000, "a wall's next draw" },
        { 2, 0x00008000, "the ground again" },
    };

    // What each draw of `scene` is tested with, through the renderer's
    // caching (DrawInSlot: the bind, then the stencil sent where it differs
    // from what was last sent or is not known) and `driver`.
    std::vector<uint32_t> Make(const std::vector<Draw>& scene, Driver& driver, bool setAgain)
    {
        Bound bound;
        std::vector<uint32_t> made;
        for (const Draw& draw : scene)
        {
            if (vk::bind_state::Bind(bound, draw.pipeline, setAgain)) driver.Bind();
            if (!bound.stencilValid || bound.stencil != draw.stencil)
            {
                driver.SetStencil(draw.stencil);
                bound.stencil = draw.stencil;
                bound.stencilValid = true;
            }
            made.push_back(driver.stencil);
        }
        return made;
    }
}

int main()
{
    using namespace vk::bind_state;

    // A Mali alone sets the state again, unless MW2_STATE_AFTER_BIND=0; no
    // switch turns it on elsewhere: an Adreno (Qualcomm's driver and Turnip
    // both report 0x5143) and every other vendor keep the commands as they were.
    Check(SetAgain(0x13B5, false), "a Mali (Arm) sets it again");
    Check(!SetAgain(0x13B5, true), "a Mali with MW2_STATE_AFTER_BIND=0 leaves the commands as they were");
    for (const uint32_t other : { 0x5143u, 0x10DEu, 0x1002u, 0x8086u, 0x1010u, 0x144Du, 0x106Bu, 0x10005u })
        for (const bool switchedOff : { false, true })
            Check(!SetAgain(other, switchedOff), "vendor " + std::to_string(other) +
                  (switchedOff ? " with" : " without") + " the switch leaves the commands as they were");

    // The same pipeline again is no bind, and forgets nothing on any device.
    for (const bool setAgain : { false, true })
    {
        Bound bound;
        bound.pipeline = 7;
        bound.viewportValid = bound.scissorValid = bound.recordValid = true;
        bound.depthBiasValid = bound.stencilValid = bound.facesValid = bound.depthTestsValid = true;
        Check(!Bind(bound, uint64_t(7), setAgain), "the pipeline bound is not bound again");
        Check(bound.depthBiasValid && bound.stencilValid && bound.facesValid && bound.depthTestsValid,
              "nothing is forgotten without a bind");
    }

    // Another pipeline: bound, and on a Mali the four set again by its draw.
    for (const bool setAgain : { false, true })
    {
        Bound bound;
        bound.pipeline = 7;
        bound.viewportValid = bound.scissorValid = bound.recordValid = true;
        bound.depthBiasValid = bound.stencilValid = bound.facesValid = bound.depthTestsValid = true;
        Check(Bind(bound, uint64_t(8), setAgain), "another pipeline is bound");
        Check(bound.pipeline == 8, "and is what is bound after");
        const bool kept = bound.depthBiasValid && bound.stencilValid && bound.facesValid && bound.depthTestsValid;
        const bool forgotten = !bound.depthBiasValid && !bound.stencilValid && !bound.facesValid &&
                               !bound.depthTestsValid;
        Check(setAgain ? forgotten : kept, setAgain ? "the tests, stencil, culling and bias are set again"
                                                    : "elsewhere they stand across the bind");
        Check(bound.viewportValid && bound.scissorValid && bound.recordValid,
              "the viewport, the scissor and the record stand either way");
    }

    // A driver that keeps the state across a bind (an Adreno, a desktop
    // GPU): the title's state at every draw, and with the rule off the same
    // commands as before it -- the stencil sent where it changes, twice.
    {
        Driver driver;
        const std::vector<uint32_t> made = Make(kScene, driver, false);
        for (size_t i = 0; i < kScene.size(); i++)
            Check(made[i] == kScene[i].stencil, std::string(kScene[i].what) + " drawn with the title's stencil");
        Check(driver.stencilSets == 2, "the stencil sent only where it changes");
        Check(driver.binds == 4, "a bind at each change of pipeline");
    }

    // The K56's driver, which does not keep it, without the rule: the
    // world's colour draws are tested with what the bind left, which is how
    // Black Ops III's map went missing.
    {
        Driver driver{ false };
        const std::vector<uint32_t> made = Make(kScene, driver, false);
        Check(made[0] == kScene[0].stencil && made[1] == kScene[1].stencil,
              "the prepasses are drawn as they were asked to be");
        Check(made[2] == kUndefined && made[3] == kUndefined && made[5] == kUndefined,
              "without the rule the world's draws after a bind are not the title's");
    }

    // The same driver with the rule: every draw with the title's state.
    {
        Driver driver{ false };
        const std::vector<uint32_t> made = Make(kScene, driver, true);
        for (size_t i = 0; i < kScene.size(); i++)
            Check(made[i] == kScene[i].stencil, std::string(kScene[i].what) + " drawn with the title's stencil");
        Check(driver.stencilSets == 5, "the stencil sent at each change and after each bind");
    }

    if (g_failures)
    {
        std::printf("%d check(s) failed\n", g_failures);
        return 1;
    }
    std::printf("bind state: all checks passed\n");
    return 0;
}
