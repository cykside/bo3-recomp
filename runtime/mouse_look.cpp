// The mouse turning the view as a mouse does (mouse_look.h).
//
// A console title turns its view with a stick, which is a rate: so many
// degrees a second at full tilt, through a response curve that flattens the
// middle of the stick, an acceleration of 1200 degrees a second squared and a
// slowing near a target. Driving that stick from the mouse (kernel/input.cpp
// still does, for an executable without the addresses below) cannot be made
// a mouse: measured in Modern Warfare 3's multiplayer at sensitivity 5, a
// thousand counts in a second turned the view 28 degrees where the PC game
// turns 110, two hundred counts in two seconds turned it 0.3 where the PC
// game turns 22, and three thousand in half a second were held to the
// stick's 260 degrees a second.
//
// The title works its view out once a frame in CL_GamepadMove, which gives
// the angles it has and the stick to AimAssist_UpdateGamePadInput and stores
// the angles that come back. The hook adds the mouse's turn to those, as the
// PC game's CL_MouseMove adds it to the same two angles: 0.022 degrees a
// count times the sensitivity, times the zoom factor the title keeps for its
// own stick (1 from the hip, the view's tangent over the hip view's down a
// sight), which is what the PC game scales its mouse by. The title's
// Sensitivity option scales it too, as it scales the stick. Pitch is not
// held here: the player movement code holds the view short of straight up
// and down and takes the excess out of the angles' offset, as for the stick.
//
// On Android the same hook turns the view for a finger on the look area and
// for the gyroscope (android/input.cpp), in every executable the four games
// have there. Through the stick a finger was no better than the mouse: the
// title's dead zone ate a slow swipe, its acceleration of 1200 degrees a
// second squared lagged a quick one and its turn rate capped it, so the same
// swipe turned the view by a different angle each time. Their turn is scaled
// by the sight's zoom alone: how far a swipe turns is the app's setting, not
// the Sensitivity option the title has for its stick.
//
// Not everything a player turns is the view. The rail guns at the end of
// Advanced Warfare's Armada are turned by the level's script, and what the
// script asks for is the rate the right stick is turning the view at, which
// the title keeps beside its aim assist (sub_82106260 hands it out): the
// view's angles went on counting a finger's swipes and the guns stood still
// (C0020). Where the function that works that rate out is known
// (T_AimAssist_TurnByStick), a finger's turn is on the stick too
// (android/input.cpp makes it, as it does where no view is being worked
// out). That function runs with the stick, so the rate is the stick's for
// whoever asks; the angles it turned are then put back, so the view is
// turned by the finger's angle alone, as before; and the rest of the aim
// assist is handed a stick at rest, as it was before the finger's turn was
// on the stick at all (it pulls towards a target only under a moving stick).
// A stick the player is holding over is never such a turn: it turns the view
// and the guns as it always did, and the finger's or the gyroscope's turn
// beside it is the angle alone.

#include <ppc_recomp_shared.h>
#include "title.h"
#include "mouse_look.h"
#include "log.h"

#include <atomic>
#include <bit>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <utility>

#if defined(T_AimAssist_UpdateInput) && (defined(_WIN32) || defined(MW2_ANDROID))

namespace
{
    using Clock = std::chrono::steady_clock;

    // AimInput and AimOutput, as AimAssist_UpdateGamePadInput reads and
    // writes them. Call of Duty 4's input is a word shorter before the
    // local client, and Black Ops III keeps it as a byte (title.h).
#ifndef T_AIM_INPUT_LOCAL_CLIENT
#define T_AIM_INPUT_LOCAL_CLIENT 44u
#endif
    constexpr uint32_t kInputLocalClient = T_AIM_INPUT_LOCAL_CLIENT;

    uint32_t LocalClient(uint8_t* base, uint32_t input)
    {
#ifdef T_AIM_INPUT_LOCAL_CLIENT_BYTE
        return PPC_LOAD_U8(input + T_AIM_INPUT_LOCAL_CLIENT_BYTE);
#else
        return PPC_LOAD_U32(input + kInputLocalClient);
#endif
    }
    constexpr uint32_t kOutputPitch = 0, kOutputYaw = 4;
    constexpr uint32_t kGamepadSensitivity = 4;

    struct
    {
        std::mutex lock;
        float right = 0, down = 0;      // the mouse's degrees not turned yet
        float exactRight = 0, exactDown = 0;    // a finger's and the gyroscope's
        long long since = 0;            // when the oldest of those was made
        Clock::time_point taken{};      // when the hook last looked
#ifdef T_AimAssist_TurnByStick
        // The right stick the title was last handed is a finger's turn (StickIsTurn).
        std::atomic<bool> stickIsTurn{ false };
        // What such a stick turned the angles by and had put back, since the
        // last line of MW2_TRACE_LOOK; the title's thread's.
        float putBackRight = 0, putBackDown = 0;
#endif
    } g;

    float Real(uint8_t* base, uint32_t address)
    {
        return std::bit_cast<float>(uint32_t(PPC_LOAD_U32(address)));
    }

    long long Nanoseconds(Clock::time_point when)
    {
        return std::chrono::duration_cast<std::chrono::nanoseconds>(when.time_since_epoch()).count();
    }
}

// The mouse needs the title's Sensitivity option, which the executables of
// Modern Warfare 2 and 3 have been found to keep.
#if defined(_WIN32) && defined(T_Gamepad_Settings)
bool mouse_look::There() { return true; }
#else
bool mouse_look::There() { return false; }
#endif

void mouse_look::Turn(float right, float down)
{
    std::lock_guard lock(g.lock);
    if (Clock::now() - g.taken > std::chrono::milliseconds(250)) g.right = g.down = 0;
    g.right += right;
    g.down += down;
}

bool mouse_look::Taking()
{
    std::lock_guard lock(g.lock);
    return Clock::now() - g.taken <= std::chrono::milliseconds(250);
}

void mouse_look::TurnExactly(float right, float down, long long since)
{
    std::lock_guard lock(g.lock);
    if (Clock::now() - g.taken > std::chrono::milliseconds(250)) g.exactRight = g.exactDown = 0;
    if (g.exactRight == 0.0f && g.exactDown == 0.0f) g.since = since;
    g.exactRight += right;
    g.exactDown += down;
}

#ifdef T_AimAssist_TurnByStick
void mouse_look::StickIsTurn(bool is) { g.stickIsTurn.store(is, std::memory_order_relaxed); }

GUEST_HOOK(T_AimAssist_TurnByStick)
{
    const uint32_t input = ctx.r3.u32, output = ctx.r4.u32;
    if (LocalClient(base, input) != 0 || !g.stickIsTurn.load(std::memory_order_relaxed))
    {
        GUEST_ORIG(T_AimAssist_TurnByStick)(ctx, base);
        return;
    }
    // The stick is a finger's turn: its rate is kept, its angles are not,
    // and what AimAssist_UpdateGamePadInput calls after this has no stick.
    const uint32_t pitch = PPC_LOAD_U32(output + kOutputPitch), yaw = PPC_LOAD_U32(output + kOutputYaw);
    GUEST_ORIG(T_AimAssist_TurnByStick)(ctx, base);
    // Yaw counts up to the left, pitch downwards.
    g.putBackRight += std::bit_cast<float>(yaw) - Real(base, output + kOutputYaw);
    g.putBackDown += Real(base, output + kOutputPitch) - std::bit_cast<float>(pitch);
    PPC_STORE_U32(output + kOutputPitch, pitch);
    PPC_STORE_U32(output + kOutputYaw, yaw);
    PPC_STORE_U32(input + T_AIM_INPUT_PITCH_AXIS, 0);
    PPC_STORE_U32(input + T_AIM_INPUT_YAW_AXIS, 0);
}
#endif

GUEST_HOOK(T_AimAssist_UpdateInput)
{
    const uint32_t input = ctx.r3.u32, output = ctx.r4.u32;
    GUEST_ORIG(T_AimAssist_UpdateInput)(ctx, base);
    // The mouse and the touch controls are the first player's.
    const uint32_t localClient = LocalClient(base, input);
    if (localClient != 0) return;

    float right, down, exactRight, exactDown;
    long long since;
    const auto now = Clock::now();
    {
        std::lock_guard lock(g.lock);
        g.taken = now;
        right = std::exchange(g.right, 0.0f);
        down = std::exchange(g.down, 0.0f);
        exactRight = std::exchange(g.exactRight, 0.0f);
        exactDown = std::exchange(g.exactDown, 0.0f);
        since = g.since;
    }

    // MW2_TRACE_LOOK: the view's angles whenever they change, with what was
    // added here and how long it had waited -- how far a swipe turned the
    // view and how soon, whichever way it was turned.
    static const bool trace = diag::Flag("MW2_TRACE_LOOK");
    const bool turned = right != 0.0f || down != 0.0f || exactRight != 0.0f || exactDown != 0.0f;
    if (!turned && !trace) return;

#ifdef T_DATA_AimAssistStatePtr    // the states are allocated: Ghosts' campaign
    const uint32_t state = PPC_LOAD_U32(T_DATA_AimAssistStatePtr);
    float scale = state ? Real(base, state + T_AIMASSIST_FOV_SCALE) : 1.0f;
#else
    float scale = Real(base, T_DATA_AimAssistState + T_AIMASSIST_FOV_SCALE);
#endif
    if (!(scale > 0.0f && scale <= 4.0f)) scale = 1.0f;
    float yaw = Real(base, output + kOutputYaw), pitch = Real(base, output + kOutputPitch);
    float addedRight = 0.0f, addedDown = 0.0f;
    if (turned)
    {
        float sensitivity = 1.0f;
#ifdef T_Gamepad_Settings
        if (right != 0.0f || down != 0.0f)
        {
            // The player's controller settings, as the title's own turn rates
            // find them; the function has returned, so its volatile registers
            // are free.
            ctx.r3.u64 = localClient;
            GUEST_FUNC(T_CL_ControllerOf)(ctx, base);
            GUEST_FUNC(T_Gamepad_Settings)(ctx, base);
            const float option = ctx.r3.u32 ? Real(base, ctx.r3.u32 + kGamepadSensitivity) : 1.0f;
            if (option > 0.0f && option <= 16.0f) sensitivity = option;
        }
#endif
        addedRight = (right * sensitivity + exactRight) * scale;
        addedDown = (down * sensitivity + exactDown) * scale;
        // Yaw counts up to the left, pitch downwards.
        yaw -= addedRight;
        pitch += addedDown;
        PPC_STORE_U32(output + kOutputYaw, std::bit_cast<uint32_t>(yaw));
        PPC_STORE_U32(output + kOutputPitch, std::bit_cast<uint32_t>(pitch));
    }
    if (trace)
    {
        static float lastYaw = 0.0f, lastPitch = 0.0f;
#ifdef T_AimAssist_TurnByStick
        // With what the stick's own turn would have been, where a finger's
        // turn is on the stick too.
        if (yaw != lastYaw || pitch != lastPitch || g.putBackRight != 0.0f || g.putBackDown != 0.0f)
        {
            const bool exact = exactRight != 0.0f || exactDown != 0.0f;
            LOGI("look: yaw %.4f pitch %.4f added %.4f %.4f zoom %.4f waited %.2f ms at %.2f ms, the stick's %.4f %.4f put back",
                 yaw, pitch, addedRight, addedDown, scale, exact ? double(Nanoseconds(now) - since) / 1e6 : 0.0,
                 double(Nanoseconds(now)) / 1e6, std::exchange(g.putBackRight, 0.0f),
                 std::exchange(g.putBackDown, 0.0f));
            lastYaw = yaw;
            lastPitch = pitch;
        }
#else
        if (yaw != lastYaw || pitch != lastPitch)
        {
            const bool exact = exactRight != 0.0f || exactDown != 0.0f;
            LOGI("look: yaw %.4f pitch %.4f added %.4f %.4f zoom %.4f waited %.2f ms at %.2f ms", yaw, pitch,
                 addedRight, addedDown, scale, exact ? double(Nanoseconds(now) - since) / 1e6 : 0.0,
                 double(Nanoseconds(now)) / 1e6);
            lastYaw = yaw;
            lastPitch = pitch;
        }
#endif
    }
}

#else

bool mouse_look::There() { return false; }
void mouse_look::Turn(float, float) {}
bool mouse_look::Taking() { return false; }
void mouse_look::TurnExactly(float, float, long long) {}

#endif
