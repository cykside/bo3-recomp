// Everything unlocked (MW2_UNLOCK_ALL, on unless "0"; docs/unlocks.md) in the
// campaign executables of Modern Warfare 2 and 3, which Special Ops is part
// of.
//
// The level unlock cheat is the title's own: the dvar mis_cheat ("Set when
// level unlock cheat is performed"), which the menus test beside the
// profile's highestMission. It is a bool registered off with no flags, so it
// is in no configuration and no profile, and the title has one function that
// sets it. That function is called here as soon as the dvar exists.
//
// What mis_cheat does not open the menus read from the profile with
// getProfileData; MW2_TRACE_UNLOCKS=1 logs each name they ask and the
// profile's answer. Nothing is written to the profile.
#include <ppc_recomp_shared.h>
#include "title.h"
#include "unlock_switch.h"
#include "log.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <strings.h>

#if defined(T_Mission_RegisterCheat) && defined(T_Mission_UnlockCheat)

GUEST_HOOK(T_Mission_RegisterCheat)
{
    GUEST_ORIG(T_Mission_RegisterCheat)(ctx, base);
    if (!unlock::Enabled()) return;
    GUEST_FUNC(T_Mission_UnlockCheat)(ctx, base);
    LOGI("unlock: MW2_UNLOCK_ALL: the title's level unlock cheat is on (mis_cheat); the profile is not changed");
}

#endif

#if defined(T_UI_GetProfileData) && defined(T_UI_PROFILE_RESULT)

// (controller = r3, operands = r4, [first operand,] result): one operand, a
// string, the field's name; the result is {type, value}, type 0 an integer.
GUEST_HOOK(T_UI_GetProfileData)
{
    const uint32_t operands = ctx.r4.u32;
#ifdef T_UI_PROFILE_FIRST_IS_ZERO
    const uint32_t first = 0;
#else
    const uint32_t first = ctx.T_UI_PROFILE_FIRST.u32;
#endif
    const uint32_t result = ctx.T_UI_PROFILE_RESULT.u32;
    GUEST_ORIG(T_UI_GetProfileData)(ctx, base);

    if (first >= 10 || PPC_LOAD_U32(operands + first * 8) != 2) return;
    const uint32_t text = PPC_LOAD_U32(operands + first * 8 + 4);
    if (!text) return;
    const char* name = reinterpret_cast<const char*>(base + text);
    if (unlock::Trace() && unlock::FirstTime(std::string("getProfileData ") + name)) {
        if (PPC_LOAD_U32(result) == 2 && PPC_LOAD_U32(result + 4)) {
            LOGI("unlock: trace getProfileData(%s): the profile says \"%s\"", name,
                 reinterpret_cast<const char*>(base + PPC_LOAD_U32(result + 4)));
        } else {
            LOGI("unlock: trace getProfileData(%s): the profile says %d (type %u)", name,
                 int32_t(PPC_LOAD_U32(result + 4)), PPC_LOAD_U32(result));
        }
    }
}

#endif
