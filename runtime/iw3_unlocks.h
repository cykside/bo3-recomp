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

    // Whether a write is a menu taking the "new" mark off an item that is in
    // truth still locked: the one write that would keep it unlocked with the
    // switch off. The rank script unlocks with a 2.
    constexpr bool WriteWouldUnlock(int32_t index, uint32_t stored, uint32_t value)
    {
        return IsMark(index) && stored == 0 && value == 1;
    }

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
