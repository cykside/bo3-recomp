// The field of view's hooks (runtime/field_of_view.cpp) of a title whose aim
// assist keeps the turn rate's scale in the middle of its update of a
// client's targets (T_DATA_AimStates in runtime/title.h), against stand-ins
// for the title's three functions that do what the title's are derived to do:
//
//   the view's angle is the title's times MW2_FOV / 65 and never above 170;
//   from the hip the pad's turn rate scale and the input's sensitivity scale
//   are 1 at any view, as on the console;
//   a state not in use, which the title does not write, is not written here
//   either: a scale left in it does not shrink call after call;
//   the console's 65 changes nothing.
//
// The guest's memory is reserved here and only the pages the hooks touch have
// memory behind them. No game code or data is involved.
#include <ppc_recomp_shared.h>
#include "title.h"
#include "live_options.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#endif

namespace
{
    constexpr double kRadians = 3.14159265358979323846 / 180.0;
    constexpr uint32_t kCg = 0x40000000u;       // where the test keeps the one client's cg
    constexpr float kTurnRatePerTangent = 2.0929139f;   // one over tan(32.5 degrees) * 0.75

    uint8_t* g_base;
    double g_titleAngle = 65.0;     // what the title's view function answers

    void Commit(uint32_t address, uint32_t size)
    {
        const uint32_t from = address & ~0xFFFFu;
        const uint32_t bytes = ((address + size + 0xFFFFu) & ~0xFFFFu) - from;
#ifdef _WIN32
        assert(VirtualAlloc(g_base + from, bytes, MEM_COMMIT, PAGE_READWRITE));
#else
        (void)from; (void)bytes;    // the whole space is mapped without reserve
#endif
    }

    float Real(uint32_t address)
    {
        const uint32_t bits = PpcLoad32(g_base, address);
        float value;
        std::memcpy(&value, &bits, 4);
        return value;
    }

    void Store(uint32_t address, float value)
    {
        uint32_t bits;
        std::memcpy(&bits, &value, 4);
        PpcStore32(g_base, address, bits);
    }

    bool Near(double a, double b) { return std::fabs(a - b) < 1e-4; }

    double Tangent(double angle) { return std::tan(angle * 0.5 * kRadians); }
}

// The hooks under test.
PPC_FUNC(GUEST_FUNC(T_CG_ViewFov));
PPC_FUNC(GUEST_FUNC(T_CG_SetViewFov));
PPC_FUNC(GUEST_FUNC(T_AimAssist_FovScale));

// The title's: the view's angle of a client.
PPC_FUNC_IMPL(GUEST_ORIG(T_CG_ViewFov))
{
    (void)base;
    ctx.f1.f64 = g_titleAngle;
}

// The title's: (local client, angle), which keeps tan(angle / 2) over
// tan(cg_fov / 2) as the input's sensitivity scale. cg_fov is 65 here.
PPC_FUNC_IMPL(GUEST_ORIG(T_CG_SetViewFov))
{
    PPCContext view = ctx;
    if (!(ctx.f1.f64 > 0.0)) GUEST_FUNC(T_CG_ViewFov)(view, base);
    else view.f1.f64 = ctx.f1.f64;
    const uint32_t cg = PPC_LOAD_U32(T_DATA_CgArray) + ctx.r3.u32 * T_CG_STRIDE;
    Store(cg + T_CG_ZOOM_SENSITIVITY, float(Tangent(view.f1.f64) / Tangent(65.0)));
}

// The title's: (local client, .., .., tan(half the width), tan(half the
// height)), which keeps the turn rate's scale in a state in use.
PPC_FUNC_IMPL(GUEST_ORIG(T_AimAssist_FovScale))
{
    const uint32_t state = T_DATA_AimStates + ctx.r3.u32 * T_AIM_STATE_STRIDE;
    if (PPC_LOAD_U8(state + T_AIM_STATE_ACTIVE) == 0) return;
    Store(state + T_AIM_TURN_RATE_SCALE, float(ctx.f2.f64) * kTurnRatePerTangent);
}

namespace
{
    // One frame of a client: the view is set and the aim assist updated with
    // the tangent of half its height. Answers the angle the view was drawn at.
    double Frame(uint32_t client)
    {
        PPCContext ctx;
        ctx.r3.u32 = client;
        GUEST_FUNC(T_CG_ViewFov)(ctx, g_base);
        const double angle = ctx.f1.f64;

        PPCContext set;
        set.r3.u32 = client;
        set.f1.f64 = 0.0;
        GUEST_FUNC(T_CG_SetViewFov)(set, g_base);

        PPCContext aim;
        aim.r3.u32 = client;
        aim.f1.f64 = Tangent(angle) * 0.75 * 16.0 / 9.0;
        aim.f2.f64 = Tangent(angle) * 0.75;
        GUEST_FUNC(T_AimAssist_FovScale)(aim, g_base);
        return angle;
    }
}

int main()
{
#ifdef _WIN32
    g_base = static_cast<uint8_t*>(VirtualAlloc(nullptr, 1ull << 32, MEM_RESERVE, PAGE_READWRITE));
#else
    g_base = static_cast<uint8_t*>(mmap(nullptr, 1ull << 32, PROT_READ | PROT_WRITE,
                                        MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0));
#endif
    assert(g_base && g_base != reinterpret_cast<uint8_t*>(-1));
    Commit(T_DATA_CgArray, 4);
    Commit(kCg + T_CG_ZOOM_SENSITIVITY, 4);
    Commit(T_DATA_AimStates, T_AIM_STATE_STRIDE * 2);
    PpcStore32(g_base, T_DATA_CgArray, kCg);
    const uint32_t state = T_DATA_AimStates;
    const uint32_t zoom = kCg + T_CG_ZOOM_SENSITIVITY;

    // MW2_FOV=100, read at the first hook.
#ifdef _WIN32
    _putenv("MW2_FOV=100");
#else
    setenv("MW2_FOV", "100", 1);
#endif

    // From the hip, a state in use: the view is 100 and both scales are the console's 1.
    g_base[state + T_AIM_STATE_ACTIVE] = 1;
    g_titleAngle = 65.0;
    assert(Near(Frame(0), 100.0));
    assert(Near(Real(state + T_AIM_TURN_RATE_SCALE), 1.0));
    assert(Near(Real(zoom), 1.0));

    // Down a sight of 40 degrees the view is 40 * 100 / 65, and the scales
    // are that view's against the hip's 100: less than 1, as a sight turns slower.
    g_titleAngle = 40.0;
    const double sight = 40.0 * 100.0 / 65.0;
    assert(Near(Frame(0), sight));
    assert(Near(Real(state + T_AIM_TURN_RATE_SCALE), Tangent(sight) / Tangent(100.0)));
    assert(Near(Real(zoom), Tangent(sight) / Tangent(100.0)));

    // Never above the title's own bound.
    g_titleAngle = 150.0;
    assert(Near(Frame(0), 170.0));

    // A state not in use is left as it is, call after call.
    g_base[state + T_AIM_STATE_ACTIVE] = 0;
    Store(state + T_AIM_TURN_RATE_SCALE, 0.7f);
    g_titleAngle = 65.0;
    for (int i = 0; i < 5; ++i) Frame(0);
    assert(Near(Real(state + T_AIM_TURN_RATE_SCALE), 0.7));

    // A second view while the game runs (the app's setting), then the console's.
    assert(live::SetFieldOfView(80.0));
    g_base[state + T_AIM_STATE_ACTIVE] = 1;
    assert(Near(Frame(0), 80.0));
    assert(Near(Real(state + T_AIM_TURN_RATE_SCALE), 1.0));
    assert(live::SetFieldOfView(65.0));
    assert(Near(Frame(0), 65.0));
    assert(Near(Real(state + T_AIM_TURN_RATE_SCALE), 1.0));
    assert(Near(Real(zoom), 1.0));
    g_titleAngle = 40.0;
    assert(Near(Frame(0), 40.0));
    assert(Near(Real(state + T_AIM_TURN_RATE_SCALE), Tangent(40.0) / Tangent(65.0)));

    std::puts("field of view: ok");
    return 0;
}
