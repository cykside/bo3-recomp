// MW2_UNLOCK_ALL: everything Advanced Warfare's multiplayer keeps behind a
// rank, a challenge, a prestige or a supply drop reads as the player's, as
// mw3_unlock_all.cpp does for Modern Warfare 3. On unless the switch is "0"
// (unlock_switch.h).
// The title's own answers are replaced while it runs, so the rank and the
// challenges stay what the player earned and a run with the switch off shows
// them again. The one thing the switch changes in the stats is which custom
// classes they hold: the player has a set made with it on and a set made
// with it off (Classes, below), because the title's menus empty a class's
// slot that holds an item he has not earned.
//
// Camouflages are rows of the unlock table ("iw5_bal27 camo13"), so the item
// check opens all 32 of title update 17's Personalize screen. The disc has
// none to open: its Create a Class finds a weapon that could be personalised
// and then adds no button for it (the update's menu adds PERSONALIZE there).
// The disc's Armory is seven pages of twelve by its own menu (NumPages, 84
// items of the 734); the update's lists them all.
//
// The item check. It matters under Xbox LIVE only: in System Link the title
// lists every weapon and attachment unlocked by itself, and signed in to
// Live a rank 1 player's Create a Class has a padlock on all but the first
// of each kind.
//
// One function answers for a row of mp/unlocktable.csv, sub_82495080
// (controller, stats, table, row, int* needed). It reads the row's type
// (column 1) and says why the row is locked, or 0:
//
//     "title", "icon"   the titleUnlocked / iconUnlocked bit, else the row's
//                       challenge (column 7), else the rank of column 2
//                       against mp/rankTable.csv: 2, with the rank in *needed
//     "loot"            what a supply drop gave (sub_82793198): 5
//     anything else     the prestige of column 15: 13; the challenge of column
//                       3, "attachmentUnlockSpecial" included: 1
//
// Its six callers are all the title has: the menus' checks through
// sub_82496258, the menu's line saying what an item needs (sub_82495680, the
// user of LUA_MENU_ITEM_LEVEL_UNLOCK_DESC and _PRESTIGE_UNLOCK_DESC), the
// answer with the experience still missing (sub_82495958), the server's check
// of a client's item (sub_824F2C98, which reads the server's clients) and the
// two that work the profile's unlock bits out afresh from the answers
// (sub_825EC5D8, sub_825EC768: a bit is set or cleared each time, so it
// follows the switch).
//
// sub_82496258(controller, table, row) is the menus' way in (the Lua
// IsItemUnlocked, sub_82719128, reaches it through sub_823CA2B8, which finds
// the row by the item's name): it answers 0 for a row whose column 21 names a
// dvar that is set, fetches the controller's stats, and answers 3 when there
// are none, so it is hooked as well.
//
// What a supply drop gave. The weapon variants and the character's gear are
// not rows the menus ask about one by one: the menus list what the player's
// inventory holds, which the title fetches from the service when the player
// signs in (title.h). The service here keeps none, so the fetch ends with no
// items; after it every weapon, variant and piece of gear of
// mp/statstable.csv that comes from a supply drop, a challenge or a purchase
// is put in the inventory by the title's own function, one of each, kept for
// ever. The inventory is the title's memory and is never sent anywhere. The
// rows that are not things to wear or carry (double XP, the supply drop roll)
// are left out: owning one starts its effect.
//
// Exo Survival's maps. The lobby opens the second, third and fourth tier of
// maps when the waves the player finished in the tier before reach a number
// the menus look up in mp/survival_level_groups.csv (50, 75 and 100; the
// first tier's is 0), with their TableLookup. A lookup in that table is
// answered from the first tier's row, so every tier needs no waves; the
// player's own waves and times are shown and kept as they are.
#include <ppc_recomp_shared.h>
#include "title.h"
#include "aw_unlock_items.h"
#include "diagnostics.h"
#include "guest.h"
#include "kernel/durable.h"
#include "kernel/kernel.h"
#include "log.h"
#include "unlock_switch.h"

#include <chrono>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#if (defined(T_Unlock_RowLocked) && defined(T_Unlock_RowLockedForController)) \
    || (defined(GHOSTS_TITLE) && defined(T_Unlock_RowUnlocked) && defined(T_Unlock_RowUnlockedForController))

namespace
{
    // On unless the switch says "0": unset is on, as in every title.
    bool UnlockAll()
    {
        static const bool on = [] {
            const bool value = unlock::Enabled();
            LOGI(value ? "unlock: every multiplayer item reads as unlocked; the stats are not changed"
                       : "unlock: MW2_UNLOCK_ALL=0: items are unlocked as the player earned them");
            return value;
        }();
        return on;
    }
}

#endif

// Ghosts' item check answers the other way round, 1 for an item that can be
// used, and has no inventory of supply drops (title.h).
#if defined(GHOSTS_TITLE) && defined(T_Unlock_RowUnlocked) && defined(T_Unlock_RowUnlockedForController)

GUEST_HOOK(T_Unlock_RowUnlocked)
{
    if (!UnlockAll()) { GUEST_ORIG(T_Unlock_RowUnlocked)(ctx, base); return; }
    ctx.r3.u64 = 1;
}

GUEST_HOOK(T_Unlock_RowUnlockedForController)
{
    if (!UnlockAll()) { GUEST_ORIG(T_Unlock_RowUnlockedForController)(ctx, base); return; }
    ctx.r3.u64 = 1;
}

#if defined(T_Squad_Lua_GetPlayerData) && defined(T_Squad_Lua_GetPlayerDataEx)

namespace
{
    // The Lua state's stack, as Advanced Warfare's below; a string's text is
    // 12 bytes into what its value points at.
    constexpr uint32_t kSquadTop = 0x24, kSquadBase = 0x28;
    constexpr uint32_t kSquadBoolean = 1, kSquadNumber = 3, kSquadString = 4;

    // What a menu asks the player's data for: the arguments, the path's words
    // in quotes.
    std::string SquadQuestion(uint8_t* base, uint32_t state)
    {
        std::string line;
        const uint32_t top = PPC_LOAD_U32(state + kSquadTop);
        uint32_t at = PPC_LOAD_U32(state + kSquadBase);
        for (int index = 0; at < top && index < 16; at += 8, index++)
        {
            const uint32_t type = PPC_LOAD_U32(at + 4) & 0xF;
            float number;
            const uint32_t raw = PPC_LOAD_U32(at);
            std::memcpy(&number, &raw, 4);
            if (index) line += ' ';
            if (type == kSquadString) line += '"' + std::string(reinterpret_cast<const char*>(base + raw + 12)) + '"';
            else line += type == kSquadNumber ? std::to_string(int(number)) : "?";
        }
        return line;
    }

    // The stack slot of the squad member's number in a question, 0 without one.
    uint32_t SquadMemberSlot(uint8_t* base, uint32_t state)
    {
        const uint32_t top = PPC_LOAD_U32(state + kSquadTop);
        for (uint32_t at = PPC_LOAD_U32(state + kSquadBase); at + 8 < top; at += 8)
        {
            if ((PPC_LOAD_U32(at + 4) & 0xF) != kSquadString) continue;
            if (std::strcmp(reinterpret_cast<const char*>(base + PPC_LOAD_U32(at) + 12), "squadMembers") != 0) continue;
            return (PPC_LOAD_U32(at + 12) & 0xF) == kSquadNumber ? at + 8 : 0;
        }
        return 0;
    }

    // Whether the title says the player has a squad member at all: the
    // question that was just answered is asked again of each member. A new
    // profile has none until its first run has chosen one, and that run is
    // left as it is. `ask` calls the title's function; its one answer is at
    // `answer`.
    template <typename Ask>
    bool SquadHasMember(uint8_t* base, uint32_t state, uint32_t answer, uint32_t slot, Ask&& ask)
    {
        const uint32_t asked = PPC_LOAD_U32(slot);
        bool has = false;
        for (int member = 0; member < awunlock::kSquadMembers && !has; member++)
        {
            const float number = float(member);
            uint32_t raw;
            std::memcpy(&raw, &number, 4);
            PPC_STORE_U32(slot, raw);
            PPC_STORE_U32(state + kSquadTop, answer);
            ask();
            if (PPC_LOAD_U32(state + kSquadTop) != answer + 8) break;
            has = (PPC_LOAD_U32(answer + 4) & 0xF) == kSquadBoolean && PPC_LOAD_U32(answer) != 0;
        }
        PPC_STORE_U32(slot, asked);
        PPC_STORE_U32(state + kSquadTop, answer + 8);
        return has;
    }

    // After the title's own answer has been pushed: the state of a squad
    // member's purchase that is not made reads as made, and a squad member
    // who is not the player's reads as his once he has one.
    template <typename Ask>
    void SquadAnswer(uint8_t* base, uint32_t state, uint32_t topBefore, const std::string& asked, const char* what, Ask&& ask)
    {
        const uint32_t top = PPC_LOAD_U32(state + kSquadTop);
        if (top != topBefore + 8) return;
        const uint32_t type = PPC_LOAD_U32(topBefore + 4) & 0xF;
        const uint32_t raw = PPC_LOAD_U32(topBefore);
        float number;
        std::memcpy(&number, &raw, 4);
        if (unlock::Trace() && unlock::FirstTime(what + asked))
        {
            const std::string says = type == kSquadBoolean ? (raw ? "true" : "false") : type == kSquadNumber ? std::to_string(number)
                : type == kSquadString ? '"' + std::string(reinterpret_cast<const char*>(base + raw + 12)) + '"' : "nothing";
            LOGI("unlock: trace: menu asks %s %s: the title says %s", what, asked.c_str(), says.c_str());
        }
        if (!UnlockAll()) return;
        if (type == kSquadNumber && number < float(awunlock::kSquadBought) && awunlock::SquadPurchase(asked))
        {
            number = float(awunlock::kSquadBought);
            uint32_t bought;
            std::memcpy(&bought, &number, 4);
            PPC_STORE_U32(topBefore, bought);
            static bool said;
            if (!said)
            {
                said = true;
                LOGI("unlock: what squad points buy reads as bought (first %s); the player's data is not changed", asked.c_str());
            }
        }
        else if (type == kSquadBoolean && !raw && awunlock::SquadMemberInUse(asked) >= 0)
        {
            const uint32_t slot = SquadMemberSlot(base, state);
            if (!slot || !SquadHasMember(base, state, topBefore, slot, ask)) return;
            PPC_STORE_U32(topBefore, 1);
            static bool said;
            if (!said)
            {
                said = true;
                LOGI("unlock: a squad member who costs squad points reads as the player's (first %s); the player's data is not changed", asked.c_str());
            }
        }
    }
}

GUEST_HOOK(T_Squad_Lua_GetPlayerData)
{
    const uint32_t state = ctx.r3.u32, top = PPC_LOAD_U32(state + kSquadTop);
    const std::string asked = SquadQuestion(base, state);
    const auto ask = [&] { ctx.r3.u64 = state; GUEST_ORIG(T_Squad_Lua_GetPlayerData)(ctx, base); };
    ask();
    const uint64_t results = ctx.r3.u64;
    SquadAnswer(base, state, top, asked, "GetPlayerData", ask);
    ctx.r3.u64 = results;
}

GUEST_HOOK(T_Squad_Lua_GetPlayerDataEx)
{
    const uint32_t state = ctx.r3.u32, top = PPC_LOAD_U32(state + kSquadTop);
    const std::string asked = SquadQuestion(base, state);
    const auto ask = [&] { ctx.r3.u64 = state; GUEST_ORIG(T_Squad_Lua_GetPlayerDataEx)(ctx, base); };
    ask();
    const uint64_t results = ctx.r3.u64;
    SquadAnswer(base, state, top, asked, "GetPlayerDataEx", ask);
    ctx.r3.u64 = results;
}

#endif

#endif

#if defined(T_Unlock_RowLocked) && defined(T_Unlock_RowLockedForController)


#if defined(T_Inventory_Received) && defined(T_Inventory_AddItem) && defined(T_StringTable_Find) \
    && defined(T_Inventory_Quantity) && defined(T_Lua_Inventory_ArmoryItems) && defined(T_Lua_Inventory_AllItems)
#define AW_UNLOCK_INVENTORY 1

namespace
{
    constexpr uint32_t kStringTable = 0x2D;     // the asset type
    constexpr int kColumnKind = 2;              // "weapon_assault", "costume", "feature", ...
    constexpr int kColumnNumber = 0x31;         // "0x100003C"
    constexpr int kColumnSource = 0x34;         // "loot", "challenge", "entitlement" or nothing

    // A cell of a string table: 0 when the table has no such cell.
    uint32_t Cell(uint8_t* base, uint32_t table, int row, int column)
    {
        const int columns = int(PPC_LOAD_U32(table + 4)), rows = int(PPC_LOAD_U32(table + 8));
        if (row < 0 || row >= rows || column < 0 || column >= columns) return 0;
        return PPC_LOAD_U32(PPC_LOAD_U32(table + 12) + uint32_t(row * columns + column) * 8);
    }

    const char* Word(uint8_t* base, uint32_t text)
    {
        return text ? reinterpret_cast<const char*>(base + text) : "";
    }

    // The first item put in each controller's inventory: while the title
    // still has it, the rest are there too.
    uint32_t g_first[4];
    uint64_t g_checked[4];

    // Every item of the table that is given, earned or bought and is a thing
    // to carry or wear goes in the controller's inventory.
    void OwnEverything(PPCContext& ctx, uint8_t* base, uint32_t controller)
    {
        const uint64_t stack = ctx.r1.u64;
        // The item is built above the frames of what is called from here.
        ctx.r1.u64 = stack - 0x100;
        const uint32_t item = ctx.r1.u32 + 0xC0;
        uint32_t first = 0;

        ctx.r3.u64 = kStringTable;
        ctx.r4.u64 = T_STR_StatsTable;
        ctx.r5.u64 = 1;
        GUEST_FUNC(T_StringTable_Find)(ctx, base);
        const uint32_t table = ctx.r3.u32;
        int added = 0;
        const int rows = table ? int(PPC_LOAD_U32(table + 8)) : 0;
        for (int row = 0; row < rows; row++)
        {
            const uint32_t kind = awunlock::InventoryKind(Word(base, Cell(base, table, row, kColumnSource)),
                Word(base, Cell(base, table, row, kColumnKind)));
            if (!kind) continue;
            const uint32_t text = Cell(base, table, row, kColumnNumber);
            const uint32_t number = text ? uint32_t(std::strtoul(reinterpret_cast<const char*>(base + text), nullptr, 16)) : 0;
            if (!number) continue;

            PPC_STORE_U32(item + 0x00, number);
            PPC_STORE_U32(item + 0x04, 1);                      // one of it
            PPC_STORE_U32(item + 0x08, 0xFFFFFFFFu);            // never expires
            PPC_STORE_U32(item + 0x0C, 0);
            PPC_STORE_U64(item + 0x10, 0x7FFFFFFFFFFFFFFFull);  // kept for ever
            PPC_STORE_U32(item + 0x18, 0);
            PPC_STORE_U32(item + 0x1C, kind);
            ctx.r3.u64 = controller;
            ctx.r4.u64 = item;
            ctx.r5.u64 = 0;     // not marked as new
            ctx.r6.u64 = 0;     // title update 17: no data with it
            ctx.r7.u64 = 0;
            GUEST_FUNC(T_Inventory_AddItem)(ctx, base);
            const int32_t place = int32_t(ctx.r3.u32);
            if (place < 0) continue;
            added++;
            if (!first) first = number;
#if defined(T_DATA_InventorySeen)
            // The update lists as new every item without this bit.
            const uint32_t seen = T_DATA_InventorySeen + controller * T_INVENTORY_CONTROLLER + uint32_t(place) * T_INVENTORY_ITEM;
            PPC_STORE_U8(seen, PPC_LOAD_U8(seen) | 2);
#endif
        }
        ctx.r1.u64 = stack;
        if (controller < 4) g_first[controller] = first;
        LOGI("unlock: %d items of %d rows put in controller %u's inventory", added, rows, controller);
    }

    // Before a menu asks about the inventory: the items are put back when
    // the title has emptied it (a player signing in again). Looked at four
    // times a second at most, since a list asks for every row.
    void Own(PPCContext& ctx, uint8_t* base, uint32_t controller)
    {
        if (!UnlockAll() || controller >= 4) return;
        const uint64_t now = uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
        if (g_checked[controller] && now - g_checked[controller] < 250) return;
        g_checked[controller] = now;
        const PPCContext saved = ctx;
        bool there = false;
        if (g_first[controller])
        {
            ctx.r3.u64 = controller;
            ctx.r4.u64 = g_first[controller];
            ctx.r5.u64 = 0;
            GUEST_FUNC(T_Inventory_Quantity)(ctx, base);
            there = int32_t(ctx.r3.u32) > 0;
        }
        if (!there) OwnEverything(ctx, base, controller);
        ctx = saved;
    }

    // A menu function's first argument, the controller.
    uint32_t LuaController(uint8_t* base, uint32_t state)
    {
        const uint32_t first = PPC_LOAD_U32(state + 0x28);
        if (first >= PPC_LOAD_U32(state + 0x24) || (PPC_LOAD_U32(first + 4) & 0xF) != 3) return 0;
        float value;
        const uint32_t raw = PPC_LOAD_U32(first);
        std::memcpy(&value, &raw, 4);
        return value >= 0 && value < 4 ? uint32_t(value) : 0;
    }
}

GUEST_HOOK(T_Inventory_Received)
{
    const uint32_t controller = ctx.r3.u32;
    GUEST_ORIG(T_Inventory_Received)(ctx, base);
    if (UnlockAll()) OwnEverything(ctx, base, controller);
}

GUEST_HOOK(T_Lua_Inventory_ArmoryItems)
{
    Own(ctx, base, LuaController(base, ctx.r3.u32));
    GUEST_ORIG(T_Lua_Inventory_ArmoryItems)(ctx, base);
}

GUEST_HOOK(T_Lua_Inventory_AllItems)
{
    Own(ctx, base, LuaController(base, ctx.r3.u32));
    GUEST_ORIG(T_Lua_Inventory_AllItems)(ctx, base);
}

#endif

GUEST_HOOK(T_Unlock_RowLocked)
{
    if (!UnlockAll()) { GUEST_ORIG(T_Unlock_RowLocked)(ctx, base); return; }
    // What the item needs, for the menu's "unlocked at ..." line: nothing.
    if (ctx.r7.u32) PPC_STORE_U32(ctx.r7.u32, 0);
    ctx.r3.u64 = 0;
}

GUEST_HOOK(T_Unlock_RowLockedForController)
{
    if (!UnlockAll()) { GUEST_ORIG(T_Unlock_RowLockedForController)(ctx, base); return; }
#if defined(AW_UNLOCK_INVENTORY)
    Own(ctx, base, ctx.r3.u32);
#endif
    ctx.r3.u64 = 0;
}


#if defined(T_Lua_GetPlayerData) && defined(T_Lua_GetPlayerDataEx) && defined(T_Lua_TableLookup) && defined(T_Lua_ToString)

namespace
{
    // The Lua state's stack: values of eight bytes, the value and then its
    // type in the low four bits (3 a number, 4 a string).
    constexpr uint32_t kLuaTop = 0x24, kLuaBase = 0x28;
    constexpr uint32_t kLuaNumber = 3, kLuaString = 4;

    uint32_t Number(float value)
    {
        uint32_t raw;
        std::memcpy(&raw, &value, 4);
        return raw;
    }

    // A menu function's argument when it is a string. lua_tolstring is not
    // asked about anything else: it turns a number into a string where it
    // lies.
    std::string Text(PPCContext& ctx, uint8_t* base, uint32_t state, uint32_t index)
    {
        const uint32_t at = PPC_LOAD_U32(state + kLuaBase) + (index - 1) * 8;
        if (at >= PPC_LOAD_U32(state + kLuaTop) || (PPC_LOAD_U32(at + 4) & 0xF) != kLuaString) return {};
        const PPCContext saved = ctx;
        ctx.r3.u64 = state;
        ctx.r4.u64 = index;
        GUEST_FUNC(T_Lua_ToString)(ctx, base);
        const uint32_t text = ctx.r3.u32;
        ctx = saved;
        return text ? std::string(reinterpret_cast<const char*>(base + text)) : std::string();
    }

    // MW2_TRACE_UNLOCKS: what a menu asked for, each question once.
    void TraceCall(PPCContext& ctx, uint8_t* base, const char* what)
    {
        const uint32_t state = ctx.r3.u32;
        const uint32_t first = PPC_LOAD_U32(state + kLuaBase), top = PPC_LOAD_U32(state + kLuaTop);
        std::string line = what;
        for (uint32_t at = first, index = 1; at < top && index <= 16; at += 8, index++)
        {
            const uint32_t type = PPC_LOAD_U32(at + 4) & 0xF;
            float number;
            const uint32_t raw = PPC_LOAD_U32(at);
            std::memcpy(&number, &raw, 4);
            line += ' ';
            line += type == kLuaString ? '"' + Text(ctx, base, state, index) + '"' : type == kLuaNumber ? std::to_string(int(number)) : "?";
        }
        if (unlock::FirstTime(line)) LOGI("unlock: trace: menu asks %s", line.c_str());
    }

#if defined(T_Stats_Group) && defined(T_Stats_Buffer)
    // The custom classes of the switch as it is now (aw_unlock_items.h): when
    // the first player's Xbox LIVE stats have been fetched, and before the
    // menu that asks reads them, the classes in them are changed for the set
    // the player made with the switch as it is, where it has changed since
    // the stats were written. The other set is kept beside the stats, in a
    // file the title is never told of (its name is none the storage service
    // lists). Without it, the title's menus empty each slot of a class that
    // holds an item the player has not earned the first time the switch is
    // off, and the classes built with everything unlocked are gone when it
    // is on again.
    bool g_classesSeen;

    void Classes(PPCContext& ctx, uint8_t* base, uint32_t controller)
    {
        if (controller != 0) return;
        const PPCContext saved = ctx;
        ctx.r3.u64 = controller;
        GUEST_FUNC(T_Stats_Group)(ctx, base);
        const uint32_t group = ctx.r3.u32;
        ctx.r3.u64 = controller;
        ctx.r4.u64 = group;
        GUEST_FUNC(T_Stats_Buffer)(ctx, base);
        const uint32_t stats = ctx.r3.u32;
        ctx = saved;
        if (!stats) { g_classesSeen = false; return; }     // signed out: fetched again later
        if (group != 0 || g_classesSeen) return;
        g_classesSeen = true;

        const uint64_t xuid = kernel::LocalLiveXuid();
        const uint8_t* const bytes = base + stats;
        const uint32_t version = uint32_t(bytes[0]) | uint32_t(bytes[1]) << 8 | uint32_t(bytes[2]) << 16 | uint32_t(bytes[3]) << 24;
        const awunlock::ClassRegion* const region = awunlock::ClassesOf(version);
        if (!xuid || !region) return;

        char name[20];
        std::snprintf(name, sizeof name, "%016llx", static_cast<unsigned long long>(xuid));
        const std::filesystem::path folder = kernel::SaveRoot() / "online" / "user" / name;
        const std::filesystem::path path = folder / "mpdata+classes";
        std::vector<uint8_t> file;
        if (std::ifstream in(path, std::ios::binary); in) file.assign(std::istreambuf_iterator<char>(in), {});
        awunlock::ClassSets sets;
        awunlock::DecodeClassSets(file, version, region->size, sets);

        std::vector<uint8_t> classes(bytes + region->offset, bytes + region->offset + region->size);
        const bool on = UnlockAll();
        const bool changed = awunlock::SwitchClasses(sets, classes, on);
        if (changed) std::memcpy(base + stats + region->offset, classes.data(), classes.size());
        const std::vector<uint8_t> kept = awunlock::EncodeClassSets(sets, version, region->size);
        if (kept != file)
        {
            std::error_code ec;
            std::filesystem::create_directories(folder, ec);
            if (!kernel::WriteFileAtomically(path, kept.data(), kept.size()))
                LOGW("unlock: the custom classes could not be kept in %s", path.string().c_str());
        }
        if (changed)
            LOGI("unlock: the custom classes are the ones made with the switch %s; the others are kept", on ? "on" : "off");
    }
#else
    void Classes(PPCContext&, uint8_t*, uint32_t) {}
#endif

    // A menu function's first argument when it is a controller's number.
    uint32_t Controller(uint8_t* base, uint32_t state)
    {
        const uint32_t first = PPC_LOAD_U32(state + kLuaBase);
        if (first >= PPC_LOAD_U32(state + kLuaTop) || (PPC_LOAD_U32(first + 4) & 0xF) != kLuaNumber) return 4;
        float value;
        const uint32_t raw = PPC_LOAD_U32(first);
        std::memcpy(&value, &raw, 4);
        return value >= 0 && value < 4 ? uint32_t(value) : 4;
    }
}

GUEST_HOOK(T_Lua_GetPlayerData)
{
    Classes(ctx, base, Controller(base, ctx.r3.u32));
    if (unlock::Trace()) TraceCall(ctx, base, "GetPlayerData");
    GUEST_ORIG(T_Lua_GetPlayerData)(ctx, base);
}

GUEST_HOOK(T_Lua_GetPlayerDataEx)
{
    Classes(ctx, base, Controller(base, ctx.r3.u32));
    if (unlock::Trace()) TraceCall(ctx, base, "GetPlayerDataEx");
    GUEST_ORIG(T_Lua_GetPlayerDataEx)(ctx, base);
}

// TableLookup(file, column to search, value to find, column to return).
GUEST_HOOK(T_Lua_TableLookup)
{
    if (unlock::Trace()) TraceCall(ctx, base, "TableLookup");
    const uint32_t state = ctx.r3.u32;
    if (UnlockAll() && Text(ctx, base, state, 1) == awunlock::kSurvivalTiers)
    {
        // The tier asked about becomes the first, which needs no waves.
        const uint32_t find = PPC_LOAD_U32(state + kLuaBase) + 2 * 8;
        if (find < PPC_LOAD_U32(state + kLuaTop) && (PPC_LOAD_U32(find + 4) & 0xF) == kLuaNumber)
            PPC_STORE_U32(find, Number(1.0f));
    }
    GUEST_ORIG(T_Lua_TableLookup)(ctx, base);
}

#endif

#endif
