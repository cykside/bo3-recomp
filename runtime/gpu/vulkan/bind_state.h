#pragma once
// What a draw that binds another pipeline sets again of the dynamic state the
// command buffer was given: the rule alone, with no device in it
// (tests/bind_state_test.cpp); renderer_draw.cpp DrawInSlot applies it.
//
// A draw queues only the dynamic state that differs from what the command
// buffer was last told (State::Bound), and Vulkan keeps that state across a
// bind of a pipeline that declares it dynamic, which every pipeline of the
// renderer does. A Mali-G57's driver (r41p0, Skyth K56) does not keep all of
// it. Black Ops III masks its world with the stencil: the weapon's depth
// prepass writes 0x80, and the world is drawn where that bit is clear
// (RB_STENCILREFMASK 00008000, EQUAL). On the K56 the whole world failed the
// test -- sky, the far mountain and the flat water plane behind the weapon --
// with nothing wrong in the stencil itself: the map came back, the weapon in
// front of it, with all of this state sent again at every draw, after every
// bind, and with the depth and stencil tests alone (test enables, compare
// operations, stencil operations) sent again after every bind. The stencil
// reference and masks alone after every bind, or all of it at the start of
// every rendering instance instead, left it broken. The rule is a Mali's
// alone: MW2_STATE_AFTER_BIND=0 turns it off there, and nothing turns it on
// elsewhere, so an Adreno's commands (Qualcomm's driver or Turnip, both
// vendor 0x5143) and every other chip's are what they were.
#include <cstdint>

namespace vk::bind_state
{
    constexpr uint32_t kArm = 0x13B5;

    // Whether a draw that binds a pipeline sets the state again: on a device
    // of Arm's (a Mali) unless `switchedOff` (MW2_STATE_AFTER_BIND=0), and
    // never on any other, whatever the switch says.
    constexpr bool SetAgain(uint32_t vendorID, bool switchedOff) { return vendorID == kArm && !switchedOff; }

    // Whether `pipeline` has to be bound for the next draw. Where it does and
    // `setAgain`, what that draw sets again is forgotten: the depth and
    // stencil tests, the stencil reference and masks, culling and winding, and
    // the depth bias. The viewport, the scissor, the record, the index buffer
    // and the pixel constants stand. `Bound` is State::Bound's shape.
    template <class Bound, class Pipeline>
    constexpr bool Bind(Bound& bound, Pipeline pipeline, bool setAgain)
    {
        if (bound.pipeline == pipeline) return false;
        bound.pipeline = pipeline;
        if (setAgain)
            bound.depthTestsValid = bound.stencilValid = bound.facesValid = bound.depthBiasValid = false;
        return true;
    }
}
