// MW2_UNLOCK_ALL (on unless it is "0", unlock_switch.h) for the IW3 engine's
// titles: what a menu asks about the player's progress is answered as a
// player who has it all would have it. Nothing is written: the stats and the
// profile stay what the player earned, and with the switch off the menus show
// that again (docs/unlocks.md).
//
// These titles have no unlock check in code. A menu's item is shown, greyed
// or given its padlock by an expression of the menu file, and the script on
// the server takes a class as the client's stats have it, without asking
// whether its weapon is unlocked (maps/mp/gametypes/_class.gsc). So the
// answers are given where an expression is run, and nowhere else:
//
//   stat( n ), statRangeAnyBitsSet( first, last, mask )
//       Both read through T_UI_StatRead, which the rank script's writes, the
//       stats' upload and the save use too; a read is answered only while
//       T_UI_RunOperator, the menus' one caller of the two, is on the stack.
//       mp/statsTable.csv gives the numbers: a weapon is 3000 and up, its
//       low sixteen bits itself (1), its attachments and its camouflages as
//       mp/attachmentTable.csv numbers them (gold is 8192) and its high
//       sixteen the "new" marks; a perk is a byte from 150, 1 once unlocked
//       and 2 while new; the features (Create a Class, the Demolitions and
//       Sniper classes, the challenges, the clan tag, the game modes a rank
//       opens) are bytes from 257.
//
//   dvarInt( name ), dvarBool( name )
//       The campaign's progress is in dvars the profile keeps: mis_01, the
//       number of missions finished, and what the collected intelligence
//       opened. The script reads them through its own getDvarInt and is not
//       answered here, so a mission finished still counts as it did.
#include <ppc_recomp_shared.h>
#include "title.h"
#include "iw3_unlocks.h"
#include "log.h"
#include "unlock_switch.h"

#include <cstdint>
#include <string>

#if defined(T_UI_OpDvarInt)

namespace
{
    bool On()
    {
        static const bool on = [] {
            const bool value = unlock::Enabled();
            if (value) LOGI("unlock: MW2_UNLOCK_ALL: the menus read everything as unlocked; the stats and the profile are not changed");
            return value;
        }();
        return on;
    }

#if defined(COD4_TITLE) && !defined(COD4_TITLE_MP)
    int32_t AnswerDvar(const char* name, int32_t value) { return iw3unlocks::AnswerDvar(iw3unlocks::kCod4Campaign, name, value); }
#else
    // The multiplayer's menus read no progress from dvars.
    int32_t AnswerDvar(const char*, int32_t value) { return value; }
#endif

    // (operand, result): the operand is {type, value} and names the dvar
    // when its type is 2; the result is {0, the number}.
    void AnswerDvarOperator(PPCContext& ctx, uint8_t* base, uint32_t operand, uint32_t result, const char* op)
    {
        if (!operand || !result || PPC_LOAD_U32(operand) != 2) return;
        const uint32_t nameAddress = PPC_LOAD_U32(operand + 4);
        if (!nameAddress) return;
        const char* name = reinterpret_cast<const char*>(base + nameAddress);
        const int32_t value = int32_t(PPC_LOAD_U32(result + 4));
        const int32_t answer = On() ? AnswerDvar(name, value) : value;
        if (unlock::Trace() && unlock::FirstTime(std::string(op) + name))
            LOGI("unlock: a menu asks %s( %s ): %d, answered %d", op, name, value, answer);
        if (answer != value) PPC_STORE_U32(result + 4, uint32_t(answer));
    }
}

GUEST_HOOK(T_UI_OpDvarInt)
{
    const uint32_t operand = ctx.r3.u32, result = ctx.r4.u32;
    GUEST_ORIG(T_UI_OpDvarInt)(ctx, base);
    AnswerDvarOperator(ctx, base, operand, result, "dvarInt");
}

GUEST_HOOK(T_UI_OpDvarBool)
{
    const uint32_t operand = ctx.r3.u32, result = ctx.r4.u32;
    GUEST_ORIG(T_UI_OpDvarBool)(ctx, base);
    AnswerDvarOperator(ctx, base, operand, result, "dvarBool");
}


#if defined(T_UI_StatRead)

namespace
{
    // The guest stack pointer of the menus' operator that is running on this
    // thread, or 0. A read with its frame below that one is the operator's.
    // Com_Error leaves by longjmp, which would leave the mark behind: a mark
    // at or below the stack pointer of a new call is such a one, and is
    // dropped.
    thread_local uint32_t t_operatorFrame = 0;

    // How many of the title's own writers of progress are running here.
    thread_local int t_progressWrites = 0;

    // The menus' writes on this thread, as far as they decide the next.
    thread_local iw3unlocks::MenuWrites t_menuWrites;
}

GUEST_HOOK(T_UI_RunOperator)
{
    const uint32_t outer = t_operatorFrame > ctx.r1.u32 ? t_operatorFrame : 0;
    t_operatorFrame = ctx.r1.u32;
    GUEST_ORIG(T_UI_RunOperator)(ctx, base);
    t_operatorFrame = outer;
}

GUEST_HOOK(T_UI_StatRead)
{
    const int32_t index = ctx.r4.s32;
    const bool menu = t_operatorFrame && ctx.r1.u32 < t_operatorFrame;
    GUEST_ORIG(T_UI_StatRead)(ctx, base);
    if (!menu) return;
    const uint32_t value = ctx.r3.u32;
    const uint32_t answer = On() ? iw3unlocks::AnswerStat(index, value) : value;
    if (unlock::Trace() && unlock::FirstTime("stat" + std::to_string(index)))
        LOGI("unlock: a menu asks stat( %d ): 0x%X, answered 0x%X", index, value, answer);
    ctx.r3.u64 = answer;
}

// The stats' own first values, and what the server sends: writes that are
// the player's progress whatever they hold. A longjmp out of either leaves
// its count up, and then no write is dropped: the title as it is.
GUEST_HOOK(T_Stats_Init)
{
    ++t_progressWrites;
    GUEST_ORIG(T_Stats_Init)(ctx, base);
    --t_progressWrites;
}

GUEST_HOOK(T_CG_ServerCommand)
{
    ++t_progressWrites;
    GUEST_ORIG(T_CG_ServerCommand)(ctx, base);
    --t_progressWrites;
}

// A menu that shows a perk or a feature takes its "new" mark off by writing
// 1 over the 2 the rank script put there. Shown one that is still locked, it
// would write that 1 over a 0, and the item would stay unlocked with the
// switch off: that one write of a menu's is dropped (iw3unlocks::MenuWrites).
GUEST_HOOK(T_UI_StatWrite)
{
    const uint32_t controller = ctx.r3.u32, value = ctx.r5.u32;
    const int32_t index = ctx.r4.s32;
    if (unlock::Trace() && (iw3unlocks::IsMark(index) || iw3unlocks::IsWeapon(index)))
        LOGI("unlock: stat %d is written 0x%X%s", index, value, t_progressWrites ? "" : " by a menu");
    if (t_progressWrites || !On()) {
        t_menuWrites.Forget();
    } else if (!iw3unlocks::IsMark(index)) {
        t_menuWrites.Drops(index, 0, value);
    } else {
        GUEST_ORIG(T_UI_StatRead)(ctx, base);
        if (t_menuWrites.Drops(index, ctx.r3.u32, value)) {
            if (unlock::Trace() && unlock::FirstTime("write" + std::to_string(index)))
                LOGI("unlock: stat %d is locked and a menu marks it seen; not written", index);
            return;
        }
        ctx.r3.u64 = controller;
        ctx.r4.s64 = index;
        ctx.r5.u64 = value;
    }
    GUEST_ORIG(T_UI_StatWrite)(ctx, base);
}

#endif

#endif
