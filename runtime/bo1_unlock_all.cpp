// MW2_UNLOCK_ALL (on unless it is "0"): everything in Black Ops reads as
// unlocked, as mw3_unlock_all.cpp does for Modern Warfare 3. Nothing is
// written to the statistics or the profile, so with the switch off the menus
// show what was earned again.
//
// The multiplayer. The title unlocks and buys everything by itself in Split
// Screen and System Link, and has four dvars that do the same anywhere:
// allItemsUnlocked, allItemsPurchased, allEmblemsUnlocked and
// allEmblemsPurchased (title.h, T_Unlock_RegisterItemDvars). Every check of
// an item, an attachment, a weapon option or an emblem reads them, the
// script's isItemLocked and isItemPurchased included, which is how a match
// takes a class. They are set as they are registered, with their reset
// values, so the title's "reset the cheat dvars" leaves them. They are not
// saved and not sent to anybody: rank, COD Points and what was bought stay
// what the player has.
//
// The campaign and Zombies. Three dvars of the profile gate the menus:
// mis_01 (how far the campaign was played: Mission Select lists that many
// missions), zombiefive_discovered ("Five", which finishing the campaign
// gives) and zombietron_discovered (Dead Ops Arcade, found at the menu's
// terminal). The terminal's own `3ARC UNLOCK` sets them to 30, 1 and 1 and
// saves the profile. Here the menus read those values and the profile never
// gets them:
//
//   - each dvar holds the larger of what the player has and the unlocked
//     value. Every write of a dvar goes through one function
//     (T_Dvar_SetVariant): a write of one of the three, by the profile as it
//     is loaded, by a script as a mission ends or by the terminal, is what
//     the player has from then on;
//   - while the profile is written from the dvars
//     (T_GamerProfile_UpdateProfileFromDvars) they hold what the player has;
//   - a level's script asks with getdvar, getdvarint or getdvarfloat and is
//     answered with what the player has, so a mission that ends is recorded
//     as the furthest one only when it is.
//
// The menus keep the dvars' addresses and read them without asking by name,
// which is why the value itself is raised rather than an answer replaced.
#include <ppc_recomp_shared.h>
#include "title.h"
#include "log.h"
#include "unlock_raised.h"
#include "unlock_switch.h"

#include <cstdint>

#if defined(BO1_TITLE)

namespace
{
    bool UnlockAll()
    {
        static const bool on = [] {
            const bool value = unlock::Enabled();
            if (value) LOGI("unlock: MW2_UNLOCK_ALL: everything reads as unlocked; nothing is saved");
            else LOGI("unlock: MW2_UNLOCK_ALL=0: everything is unlocked as it is earned");
            return value;
        }();
        return on;
    }
}

#if defined(T_Unlock_RegisterItemDvars)

namespace
{
    // Sets a bool dvar the title registered and keeps at `slot`.
    void SetBool(uint8_t* base, uint32_t slot, const char* name)
    {
        const uint32_t dvar = PPC_LOAD_U32(slot);
        if (!dvar || PPC_LOAD_U32(dvar + T_DVAR_TYPE) != T_DVAR_TYPE_BOOL) {
            LOGW("unlock: %s is not a bool dvar at %08X; left alone", name, dvar);
            return;
        }
        PPC_STORE_U8(dvar + T_DVAR_VALUE, 1);
        PPC_STORE_U8(dvar + T_DVAR_LATCHED, 1);
        PPC_STORE_U8(dvar + T_DVAR_RESET, 1);
    }
}

GUEST_HOOK(T_Unlock_RegisterItemDvars)
{
    GUEST_ORIG(T_Unlock_RegisterItemDvars)(ctx, base);
    if (!UnlockAll()) return;
    SetBool(base, T_DATA_AllItemsUnlockedDvar, "allItemsUnlocked");
    SetBool(base, T_DATA_AllItemsPurchasedDvar, "allItemsPurchased");
}

GUEST_HOOK(T_Unlock_RegisterEmblemDvars)
{
    GUEST_ORIG(T_Unlock_RegisterEmblemDvars)(ctx, base);
    if (!UnlockAll()) return;
    SetBool(base, T_DATA_AllEmblemsUnlockedDvar, "allEmblemsUnlocked");
    SetBool(base, T_DATA_AllEmblemsPurchasedDvar, "allEmblemsPurchased");
}

#endif

#if defined(T_Dvar_SetVariant)

namespace
{
    // { name, { what the terminal's `3ARC UNLOCK` sets, what the player has } }
    struct Gate
    {
        const char* name;
        unlock::Raised book;
        uint32_t dvar = 0;      // the guest's dvar, once it is registered
        uint32_t type = 0;
    };
    Gate g_gates[] = { { "mis_01", { 30 } }, { "zombiefive_discovered", { 1 } }, { "zombietron_discovered", { 1 } } };

    // The title's hash of a dvar's name (sub_82375AC8).
    uint32_t Hash(const char* name)
    {
        uint32_t hash = 5381;
        for (; *name; ++name) hash = hash * 33 + uint32_t((*name >= 'A' && *name <= 'Z') ? *name + 32 : *name);
        return hash;
    }

    int32_t Value(uint8_t* base, const Gate& gate)
    {
        return gate.type == T_DVAR_TYPE_BOOL ? PPC_LOAD_U8(gate.dvar + T_DVAR_VALUE)
                                             : int32_t(PPC_LOAD_U32(gate.dvar + T_DVAR_VALUE));
    }

    void Store(uint8_t* base, const Gate& gate, int32_t value)
    {
        if (gate.type == T_DVAR_TYPE_BOOL) PPC_STORE_U8(gate.dvar + T_DVAR_VALUE, uint8_t(value));
        else PPC_STORE_U32(gate.dvar + T_DVAR_VALUE, uint32_t(value));
    }

    // The three dvars hold what the menus are to read...
    void Raise(uint8_t* base)
    {
        for (const Gate& gate : g_gates)
            if (gate.dvar) Store(base, gate, gate.book.Shown());
    }

    // ...or what the player has.
    void Lower(uint8_t* base)
    {
        for (const Gate& gate : g_gates)
            if (gate.dvar) Store(base, gate, gate.book.earned);
    }

    // Finds the dvars that are registered by now; what one holds then is the
    // player's.
    void Find(PPCContext& ctx, uint8_t* base)
    {
        for (Gate& gate : g_gates) {
            if (gate.dvar) continue;
            const PPCContext saved = ctx;
            ctx.r3.u64 = Hash(gate.name);
            GUEST_FUNC(T_Dvar_FindByHash)(ctx, base);
            const uint32_t dvar = ctx.r3.u32;
            ctx = saved;
            const uint32_t type = dvar ? PPC_LOAD_U32(dvar + T_DVAR_TYPE) : 0;
            if (!dvar || (type != T_DVAR_TYPE_BOOL && type != T_DVAR_TYPE_INT)) continue;
            gate.type = type;
            gate.dvar = dvar;
            gate.book.Found([&] { return Value(base, gate); }, [&](int32_t value) { Store(base, gate, value); });
            LOGI("unlock: %s is %d in the profile and reads as %d in the menus", gate.name, gate.book.earned,
                 gate.book.Shown());
        }
    }
}

// (dvar, the value in r4 and r5, source)
GUEST_HOOK(T_Dvar_SetVariant)
{
    Gate* written = nullptr;
    if (UnlockAll())
        for (Gate& gate : g_gates)
            if (gate.dvar && gate.dvar == ctx.r3.u32) written = &gate;
    if (!written) { GUEST_ORIG(T_Dvar_SetVariant)(ctx, base); return; }
    const int32_t was = written->book.earned;
    written->book.Written([&] { return Value(base, *written); },
                          [&](int32_t value) { Store(base, *written, value); },
                          [&] { GUEST_ORIG(T_Dvar_SetVariant)(ctx, base); });
    if (written->book.earned != was) LOGI("unlock: %s is now %d in the profile", written->name, written->book.earned);
}

GUEST_HOOK(T_GamerProfile_UpdateDvarsFromProfile)
{
    GUEST_ORIG(T_GamerProfile_UpdateDvarsFromProfile)(ctx, base);
    if (!UnlockAll()) return;
    Find(ctx, base);
    Raise(base);
}

GUEST_HOOK(T_GamerProfile_UpdateProfileFromDvars)
{
    if (!UnlockAll()) { GUEST_ORIG(T_GamerProfile_UpdateProfileFromDvars)(ctx, base); return; }
    Find(ctx, base);
    Lower(base);
    GUEST_ORIG(T_GamerProfile_UpdateProfileFromDvars)(ctx, base);
    Raise(base);
}

// The script's getdvar, getdvarint and getdvarfloat.
#define BO1_SCRIPT_READS(name)                                              \
    GUEST_HOOK(name)                                                        \
    {                                                                       \
        if (!UnlockAll()) { GUEST_ORIG(name)(ctx, base); return; }          \
        Lower(base);                                                        \
        GUEST_ORIG(name)(ctx, base);                                        \
        Raise(base);                                                        \
    }
BO1_SCRIPT_READS(T_Scr_GetDvar)
BO1_SCRIPT_READS(T_Scr_GetDvarInt)
BO1_SCRIPT_READS(T_Scr_GetDvarFloat)
#undef BO1_SCRIPT_READS

#endif

#endif
