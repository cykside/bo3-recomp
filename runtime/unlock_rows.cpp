// Everything unlocked (MW2_UNLOCK_ALL, on unless "0"; docs/unlocks.md) in the
// executables that decide an item by a row of unlocktable.csv and keep books
// of the answers: Modern Warfare 2's multiplayer (mp/unlocktable.csv), Modern
// Warfare 3's multiplayer (the same; mw3_unlock_all.cpp has what its menus
// and its script read besides) and Modern Warfare 3's campaign executable,
// whose Special Ops has sp/unlocktable.csv.
//
// One function answers for a row, (stats, table, row), from the row's type
// (column 1), the rank its column 2 names and the challenges of its column 3;
// a second fetches a controller's stats for it and answers 0 without them.
// Both answer 1 here, which is every weapon, attachment, camouflage, perk,
// piece of equipment, killstreak, title, emblem and feature (Create a Class
// itself is one) in the menus, and the script's isItemUnlocked when a match
// gives a player the class.
//
// Nothing is written to the stats, which takes one exception to the above.
// The title walks the whole table to keep books: which rows were unlocked
// when the stats arrived, which have been unlocked since (it sets their
// "...New" flags in the stats, the menus' NEW marks) and which titles and
// emblems a rank or a challenge has given (it sets their titleUnlocked /
// iconUnlocked bits). Those walks get the title's own answers, so the stats
// hold what the player earned and nothing else, and switching this off shows
// exactly that again.
#include <ppc_recomp_shared.h>
#include "title.h"
#include "unlock_switch.h"
#include "log.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <strings.h>

#if defined(T_Unlock_RowUnlocked) && defined(T_Unlock_RowUnlockedForController) \
    && defined(T_Unlock_InitRows) && defined(T_Unlock_MarkNew) && defined(T_Unlock_GrantCards)

namespace
{
    bool UnlockAll()
    {
        static const bool on = [] {
            const bool value = unlock::Enabled();
            if (value) LOGI("unlock: MW2_UNLOCK_ALL: every item reads as unlocked; the stats are not changed");
            return value;
        }();
        return on;
    }

    // Inside one of the title's walks of the table, on this thread: the
    // answers are the title's own there.
    thread_local int g_books = 0;

    // A row of a StringTable ({name, columns, rows, cells}, a cell 8 bytes with
    // the text first), its first cells joined.
    std::string RowText(uint8_t* base, uint32_t table, uint32_t row)
    {
        if (!table) return "(no table)";
        const uint32_t columns = PPC_LOAD_U32(table + 4);
        const uint32_t rows = PPC_LOAD_U32(table + 8);
        const uint32_t cells = PPC_LOAD_U32(table + 12);
        if (!cells || row >= rows || columns > 256) return "(row " + std::to_string(row) + ")";
        std::string text;
        for (uint32_t column = 0; column < std::min<uint32_t>(columns, 4); ++column) {
            const uint32_t cell = PPC_LOAD_U32(cells + (row * columns + column) * 8);
            if (column) text += ',';
            if (cell) text += reinterpret_cast<const char*>(base + cell);
        }
        return text;
    }
}

// A check of a table's row (stats or controller = r3, table = r4, row = r5).
#define UNLOCK_ROW_HOOK(name)                                                   \
    GUEST_HOOK(name)                                                            \
    {                                                                           \
        const uint32_t table = ctx.r4.u32, row = ctx.r5.u32;                    \
        const bool raise = UnlockAll() && g_books == 0;                         \
        if (!raise || unlock::Trace()) GUEST_ORIG(name)(ctx, base);             \
        if (unlock::Trace() && g_books == 0) {                                  \
            const std::string what = RowText(base, table, row);                 \
            if (unlock::FirstTime(#name " " + what))                            \
                LOGI("unlock: trace %s(%s): the title answers %u", #name, what.c_str(), ctx.r3.u32); \
        }                                                                       \
        if (raise) ctx.r3.u64 = 1;                                              \
    }

// One of the title's walks of the whole table.
#define UNLOCK_BOOKS_HOOK(name)                                                 \
    GUEST_HOOK(name)                                                            \
    {                                                                           \
        ++g_books;                                                              \
        GUEST_ORIG(name)(ctx, base);                                            \
        --g_books;                                                              \
    }

UNLOCK_ROW_HOOK(T_Unlock_RowUnlocked)
UNLOCK_ROW_HOOK(T_Unlock_RowUnlockedForController)
UNLOCK_BOOKS_HOOK(T_Unlock_InitRows)
UNLOCK_BOOKS_HOOK(T_Unlock_MarkNew)
UNLOCK_BOOKS_HOOK(T_Unlock_GrantCards)
#ifdef T_Unlock_ProfileCards
UNLOCK_BOOKS_HOOK(T_Unlock_ProfileCards)
#endif
#ifdef T_Unlock_ProfileItems
UNLOCK_BOOKS_HOOK(T_Unlock_ProfileItems)
#endif
#ifdef T_Unlock_GrantTitle
UNLOCK_BOOKS_HOOK(T_Unlock_GrantTitle)
#endif
#ifdef T_Unlock_GrantIcon
UNLOCK_BOOKS_HOOK(T_Unlock_GrantIcon)
#endif

#if defined(T_Profile_IconUnlocked) && defined(T_Profile_TitleUnlocked) && defined(T_Profile_ItemUnlocked)
// A bit of the profile (local client = r3, index = r4): what the Callsign
// menus ask of a title or an emblem.
#define UNLOCK_BIT_HOOK(name)                                                   \
    GUEST_HOOK(name)                                                            \
    {                                                                           \
        const uint32_t index = ctx.r4.u32;                                      \
        const bool raise = UnlockAll() && g_books == 0;                         \
        if (!raise || unlock::Trace()) GUEST_ORIG(name)(ctx, base);             \
        if (unlock::Trace() && g_books == 0 && unlock::FirstTime(#name " " + std::to_string(index))) \
            LOGI("unlock: trace %s(%u): the title answers %u", #name, index, ctx.r3.u32); \
        if (raise) ctx.r3.u64 = 1;                                              \
    }

UNLOCK_BIT_HOOK(T_Profile_IconUnlocked)
UNLOCK_BIT_HOOK(T_Profile_TitleUnlocked)
UNLOCK_BIT_HOOK(T_Profile_ItemUnlocked)
#endif

#if defined(T_UI_GetPlayerData) && !defined(T_Scr_GetPlayerData)
namespace
{
    // A menu's getPlayerData path, its strings and numbers joined by dots:
    // operands are 8 bytes {type, value}, type 2 a string, their count at +0x50.
    std::string PathText(uint8_t* base, uint32_t operands, uint32_t first)
    {
        std::string text;
        const uint32_t count = std::min<uint32_t>(PPC_LOAD_U32(operands + 0x50), 10);
        for (uint32_t i = first; i < count; ++i) {
            const uint32_t value = PPC_LOAD_U32(operands + i * 8 + 4);
            if (i > first) text += '.';
            if (PPC_LOAD_U32(operands + i * 8) != 2) text += std::to_string(value);
            else if (value) text += reinterpret_cast<const char*>(base + value);
        }
        return text;
    }

#if defined(T_StringTable_GetAsset) && defined(T_STR_RankTable)
    // The experience the highest rank of the rank table starts at: the
    // largest number of its column 2. A StringTable is {name, columns, rows,
    // cells}, a cell 8 bytes with the text first. Kept once the table has rows.
    int32_t TopRankExperience(PPCContext& ctx, uint8_t* base)
    {
        static int32_t found = 0;
        if (found > 0) return found;

        // The caller's frame is in use above r1; the call gets one of its own
        // below, with the result's word in it.
        const PPCContext saved = ctx;
        const uint32_t frame = saved.r1.u32 - 0x100;
        const uint32_t out = frame + 0x80;
        PPC_STORE_U32(out, 0);
        ctx.r1.u64 = frame;
        ctx.r3.u64 = T_STR_RankTable;
        ctx.r4.u64 = out;
        GUEST_FUNC(T_StringTable_GetAsset)(ctx, base);
        const uint32_t table = PPC_LOAD_U32(out);
        ctx = saved;
        if (!table) return 0;

        const uint32_t columns = PPC_LOAD_U32(table + 4);
        const uint32_t rows = PPC_LOAD_U32(table + 8);
        const uint32_t cells = PPC_LOAD_U32(table + 12);
        if (!cells || columns < 3 || columns > 256 || !rows || rows > 4096) return 0;
        int32_t most = 0;
        for (uint32_t row = 0; row < rows; ++row) {
            const uint32_t text = PPC_LOAD_U32(cells + (row * columns + 2) * 8);
            if (!text) continue;
            const long value = std::strtol(reinterpret_cast<const char*>(base + text), nullptr, 10);
            if (value > most && value <= 0x3FFFFFFF) most = int32_t(value);
        }
        if (most > 0) {
            found = most;
            LOGI("unlock: the menus read the rank as the highest, experience %d (%u rows of the rank table)", most, rows);
        }
        return most;
    }
#endif
}

// (controller = r3, operands = r4, first operand = r5, result = r6)
GUEST_HOOK(T_UI_GetPlayerData)
{
    const uint32_t operands = ctx.r4.u32;
    const uint32_t first = ctx.r5.u32;
    const uint32_t result = ctx.r6.u32;
    // (the frame the table is read on, should it be read, is below this one)
    GUEST_ORIG(T_UI_GetPlayerData)(ctx, base);
#if defined(T_StringTable_GetAsset) && defined(T_STR_RankTable)
    // Special Ops opens its Survival maps and its armouries by the rank,
    // which the menus work out from "experience" themselves.
    if (UnlockAll() && PPC_LOAD_U32(result) == 0 && first < 10 && first + 1 == PPC_LOAD_U32(operands + 0x50)
        && PPC_LOAD_U32(operands + first * 8) == 2) {
        const uint32_t name = PPC_LOAD_U32(operands + first * 8 + 4);
        if (name && !strcasecmp(reinterpret_cast<const char*>(base + name), "experience")) {
            const int32_t earned = int32_t(PPC_LOAD_U32(result + 4));
            const int32_t top = TopRankExperience(ctx, base);
            if (unlock::Trace() && unlock::FirstTime("getPlayerData experience"))
                LOGI("unlock: trace getPlayerData(experience): the stats say %d", earned);
            if (earned < top) PPC_STORE_U32(result + 4, uint32_t(top));
            return;
        }
    }
#endif
    if (!unlock::Trace()) return;
    const std::string path = PathText(base, operands, first);
    if (!unlock::FirstTime("getPlayerData " + path)) return;
    if (PPC_LOAD_U32(result) == 2 && PPC_LOAD_U32(result + 4)) {
        LOGI("unlock: trace getPlayerData(%s): the stats say \"%s\"", path.c_str(),
             reinterpret_cast<const char*>(base + PPC_LOAD_U32(result + 4)));
    } else {
        LOGI("unlock: trace getPlayerData(%s): the stats say %d (type %u)", path.c_str(),
             int32_t(PPC_LOAD_U32(result + 4)), PPC_LOAD_U32(result));
    }
}
#endif

#if defined(T_Rank_Scr_GetPlayerData) && defined(T_Rank_Scr_SetPlayerData) && defined(T_Rank_Scr_AddInt) \
    && defined(T_Rank_Scr_GetString) && defined(T_Rank_ScrVm) && defined(T_StringTable_GetAsset) && defined(T_STR_RankTable)
// Special Ops' script reads the rank as well: a Survival match opens its
// three armouries and what each sells by the rank it works out from
// getPlayerData("experience"), and writes the experience back as the match
// earns it, setPlayerData("experience", what it read + what was earned). So
// the read is raised to the highest rank's, what it was raised by is kept for
// the player, and the write has it taken off again: the stats get what the
// player had plus what the match earned, never the raised number. A write of
// less than the raised number did not come from that read (experience only
// grows) and goes through as it is, so nothing earned can be lowered.
namespace
{
    // The script runs on one thread. Players are the script's entities 0..3.
    constexpr uint32_t kPlayers = 4;
    int32_t g_lift[kPlayers]{};      // what a player's last read of the experience was raised by
    int32_t g_had[kPlayers]{};       // what the stats said at that read
    int32_t* g_reading = nullptr;    // the read in progress is one of those

    // The script's call: its arguments' count at +0x18 of the VM's state, the
    // first argument's slot at +0x10 and each next one 8 bytes below, a slot
    // {value, type} with type 2 a string and 6 an integer.
    uint32_t ArgumentCount(uint8_t* base) { return PPC_LOAD_U32(T_Rank_ScrVm + 0x18); }
    uint32_t ArgumentSlot(uint8_t* base, uint32_t index) { return PPC_LOAD_U32(T_Rank_ScrVm + 0x10) - index * 8; }

    // The first argument when it is a string, on a frame of its own below the hook's.
    const char* FirstName(PPCContext& ctx, uint8_t* base)
    {
        if (!ArgumentCount(base) || PPC_LOAD_U32(ArgumentSlot(base, 0) + 4) != 2) return nullptr;
        const PPCContext saved = ctx;
        ctx.r1.u64 = saved.r1.u32 - 0x100;
        ctx.r3.u64 = 0;
        GUEST_FUNC(T_Rank_Scr_GetString)(ctx, base);
        const uint32_t text = ctx.r3.u32;
        ctx = saved;
        return text ? reinterpret_cast<const char*>(base + text) : nullptr;
    }
}

// (the player's entity reference = r3, its number in the top 16 bits; the path is the script call's arguments)
GUEST_HOOK(T_Rank_Scr_GetPlayerData)
{
    const uint32_t player = ctx.r3.u32 >> 16;
    const char* name = FirstName(ctx, base);
    if (unlock::Trace() && name && unlock::FirstTime(std::string("script get ") + name))
        LOGI("unlock: trace the script's getPlayerData(%s%s)", name, ArgumentCount(base) > 1 ? ", ..." : "");
    if (UnlockAll() && player < kPlayers && name && ArgumentCount(base) == 1 && !strcasecmp(name, "experience"))
        g_reading = &g_lift[player];
    GUEST_ORIG(T_Rank_Scr_GetPlayerData)(ctx, base);
    g_reading = nullptr;
}

// (value = r3)
GUEST_HOOK(T_Rank_Scr_AddInt)
{
    if (int32_t* lift = g_reading) {
        g_reading = nullptr;
        const int32_t earned = ctx.r3.s32;
        const int32_t top = TopRankExperience(ctx, base);
        *lift = earned < top ? top - earned : 0;
        g_had[lift - g_lift] = earned;
        if (*lift) {
            if (unlock::FirstTime("script experience raised"))
                LOGI("unlock: the script reads the experience as %d, the highest rank's; the stats say %d and keep it", top, earned);
            ctx.r3.s64 = top;
        }
    }
    GUEST_ORIG(T_Rank_Scr_AddInt)(ctx, base);
}

// (the player's entity reference = r3; the path and then the value are the script call's arguments)
GUEST_HOOK(T_Rank_Scr_SetPlayerData)
{
    const uint32_t player = ctx.r3.u32 >> 16;
    const char* name = FirstName(ctx, base);
    if (unlock::Trace() && name) {
        // The last argument is the value; its number when it is an integer.
        const uint32_t last = ArgumentSlot(base, ArgumentCount(base) - 1);
        const std::string value = PPC_LOAD_U32(last + 4) == 6 ? std::to_string(int32_t(PPC_LOAD_U32(last))) : "(not a number)";
        const bool told = !strncasecmp(name, "armory", 6) || !strcasecmp(name, "experience");
        if (unlock::FirstTime(std::string("script set ") + name + (told ? " " + value : "")))
            LOGI("unlock: trace the script's setPlayerData(%s%s) = %s", name, ArgumentCount(base) > 2 ? ", ..." : "", value.c_str());
    }
    const uint32_t slot = ArgumentSlot(base, 1);
    if (UnlockAll() && player < kPlayers && g_lift[player] > 0 && name && ArgumentCount(base) == 2
        && !strcasecmp(name, "experience") && PPC_LOAD_U32(slot + 4) == 6) {
        const int32_t written = int32_t(PPC_LOAD_U32(slot));
        const int32_t honest = written - g_lift[player];
        if (honest < g_had[player]) { GUEST_ORIG(T_Rank_Scr_SetPlayerData)(ctx, base); return; }
        static int32_t said = -1;
        if (said != honest) {
            said = honest;
            LOGI("unlock: the script writes the experience %d; the stats get %d, what was earned", written, honest);
        }
        PPC_STORE_U32(slot, uint32_t(honest));
        GUEST_ORIG(T_Rank_Scr_SetPlayerData)(ctx, base);
        PPC_STORE_U32(slot, uint32_t(written));
        return;
    }
    GUEST_ORIG(T_Rank_Scr_SetPlayerData)(ctx, base);
}
#endif

#endif
