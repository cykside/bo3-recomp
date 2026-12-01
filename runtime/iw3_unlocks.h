#pragma once
// What the IW3 engine's menus are answered with while everything reads as
// unlocked (iw3_unlock_all.cpp, MW2_UNLOCK_ALL; docs/unlocks.md). The numbers
// are the titles' own: the stats of mp/statsTable.csv and the bits of
// mp/attachmentTable.csv, the same in both titles of this engine.
#include <cstdint>
#include <string_view>

namespace iw3unlocks
{
    // A perk, a piece of equipment: a byte, 0 locked, 2 newly unlocked, 1
    // unlocked and seen.
    constexpr int32_t kPerkFirst = 150, kPerkLast = 199;
    // The features a rank opens (Create a Class, the Demolitions and Sniper
    // classes, the challenges, the clan tag, game modes): bytes of the same
    // kind.
    constexpr int32_t kFeatureFirst = 257, kFeatureLast = 264;
    // A weapon: bit 0 itself, the rest of the low sixteen its attachments
    // and camouflages, the high sixteen the "new" mark of each.
    constexpr int32_t kWeaponFirst = 3000, kWeaponLast = 3149;
    constexpr uint32_t kWeaponUnlocks = 0xFFFF;

    constexpr bool IsMark(int32_t index)
    {
        return (index >= kPerkFirst && index <= kPerkLast) || (index >= kFeatureFirst && index <= kFeatureLast);
    }

    constexpr bool IsWeapon(int32_t index)
    {
        return index >= kWeaponFirst && index <= kWeaponLast;
    }

    // What a menu's stat( index ) reads for a stat that holds `value`: never
    // less than the player has, and no "new" mark that was not there.
    constexpr uint32_t AnswerStat(int32_t index, uint32_t value)
    {
        if (IsWeapon(index)) return value | kWeaponUnlocks;
        if (IsMark(index)) return value ? value : 1;
        return value;
    }

    // A menu's writes of the stats, one after another, and which of them is
    // dropped: the one that would keep a locked item unlocked with the switch
    // off. A menu takes the "new" mark off an item it shows by writing 1 over
    // the 2 the rank script unlocked it with; shown a locked one, it would
    // write that 1 over a 0. The menus write twice, the stat without its
    // "new" bit and then the 1: the first is 0 over the 2 of an item the
    // player has, and the 1 that follows it is the player's own.
    struct MenuWrites
    {
        // The mark a menu has just written 0 over an unlocked value of.
        int32_t cleared = -1;

        constexpr void Forget() { cleared = -1; }

        // Whether the write of `value` over `stored` is dropped.
        constexpr bool Drops(int32_t index, uint32_t stored, uint32_t value)
        {
            const bool wasCleared = cleared == index;
            cleared = IsMark(index) && stored != 0 && value == 0 ? index : -1;
            return IsMark(index) && stored == 0 && value == 1 && !wasCleared;
        }
    };

    // A dvar of the profile that a menu reads, and the least it is answered
    // with: a number to reach, and bits to have.
    struct MenuDvar
    {
        std::string_view name;
        int32_t atLeast;
        int32_t bits;
    };

    template <size_t N>
    constexpr int32_t AnswerDvar(const MenuDvar (&dvars)[N], std::string_view name, int32_t value)
    {
        for (const MenuDvar& dvar : dvars) {
            if (dvar.name != name) continue;
            return (value > dvar.atLeast ? value : dvar.atLeast) | dvar.bits;
        }
        return value;
    }

    // Call of Duty 4's campaign: twenty missions, which open Mission Select's
    // entries and, all finished, Arcade Mode and the cheats' menu; thirty
    // pieces of enemy intelligence, which open the cheats one by one.
    inline constexpr MenuDvar kCod4Campaign[] = {
        { "mis_01", 20, 0 },
        { "cheat_points", 30, 0 },
    };
    // World at War's campaign: fifteen missions; a bit for each of the
    // thirteen Death Cards (maps/_collectibles.gsc), which the co-op lobby
    // offers.
    inline constexpr MenuDvar kWawCampaign[] = {
        { "mis_01", 15, 0 },
        { "cheat_items_set1", 0, 0x1FFF },
    };

    // World at War's multiplayer: the prestige, and the five class slots it
    // opens (Custom 6 to 10, at the 1st, 2nd, 4th, 7th and 10th). A menu's
    // statement that only compares the prestige with a number written in the
    // menu is one of those gates ("stat( 2326 ) > 6"), and reads the last
    // slot's prestige there; one that looks the prestige up or adds to it
    // (the rank's icon, Prestige Mode's own entry) reads the player's.
    constexpr int32_t kPrestige = 2326;
    constexpr uint32_t kPrestigeOfClasses = 10;

    // The menus' operators, as the title numbers them.
    constexpr int32_t kOpRightParen = 1, kOpLessThan = 8, kOpNotEqual = 13, kOpStat = 32;

    // One entry of a statement: an operator, a whole number, or anything else.
    struct Entry
    {
        enum Kind { Operator, Number, Other } kind;
        int32_t value;
    };

    // Whether a statement of `count` entries, entry(i) giving each, asks the
    // prestige and does nothing with it but compare it with numbers.
    template <typename EntryAt>
    constexpr bool GatesByPrestige(uint32_t count, EntryAt entry)
    {
        bool asks = false;
        for (uint32_t i = 0; i + 1 < count; ++i) {
            const Entry op = entry(i), operand = entry(i + 1);
            if (op.kind != Entry::Operator || op.value != kOpStat) continue;
            if (operand.kind != Entry::Number || operand.value != kPrestige) continue;
            if (i + 4 >= count) return false;
            const Entry close = entry(i + 2), compare = entry(i + 3), with = entry(i + 4);
            if (close.kind != Entry::Operator || close.value != kOpRightParen) return false;
            if (compare.kind != Entry::Operator || compare.value < kOpLessThan || compare.value > kOpNotEqual) return false;
            if (with.kind != Entry::Number) return false;
            asks = true;
        }
        return asks;
    }

    // What such a statement reads for a prestige of `value`.
    constexpr uint32_t AnswerPrestigeGate(uint32_t value)
    {
        return value > kPrestigeOfClasses ? value : kPrestigeOfClasses;
    }

    // What the class script reads: it loads the five slots when the number
    // is not 0, and does nothing else with it.
    constexpr uint32_t AnswerClassScript(uint32_t value)
    {
        return value ? value : 1;
    }
}
