#pragma once
// Stand-in for the generated ppc_recomp_shared.h for the field of view's test
// (tests/field_of_view_test.cpp): the registers the hooks of
// runtime/field_of_view.cpp read and the big-endian memory accessors, over a
// guest space the test reserves. No recompiled code and no game data.
#include <cstdint>
#include <cstring>

struct PPCRegister
{
    union { int64_t s64; uint64_t u64; int32_t s32; uint32_t u32; double f64; };
    PPCRegister() : u64(0) {}
};

struct PPCContext
{
    PPCRegister r3, r4, r5, f1, f2;
};

using PPCFunc = void(PPCContext& ctx, uint8_t* base);

#define PPC_FUNC(x) void x(PPCContext& ctx, uint8_t* base)
#define PPC_FUNC_IMPL(x) void x(PPCContext& ctx, uint8_t* base)

inline uint32_t PpcLoad32(const uint8_t* base, uint32_t address)
{
    const uint8_t* at = base + address;
    return uint32_t(at[0]) << 24 | uint32_t(at[1]) << 16 | uint32_t(at[2]) << 8 | at[3];
}

inline void PpcStore32(uint8_t* base, uint32_t address, uint32_t value)
{
    uint8_t* at = base + address;
    at[0] = uint8_t(value >> 24);
    at[1] = uint8_t(value >> 16);
    at[2] = uint8_t(value >> 8);
    at[3] = uint8_t(value);
}

#define PPC_LOAD_U8(x) (base[(x)])
#define PPC_LOAD_U32(x) PpcLoad32(base, (x))
#define PPC_STORE_U32(x, y) PpcStore32(base, (x), (y))
