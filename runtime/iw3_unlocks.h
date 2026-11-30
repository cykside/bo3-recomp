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
}
