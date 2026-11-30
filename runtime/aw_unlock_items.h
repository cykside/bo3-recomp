#pragma once
// MW2_UNLOCK_ALL for Advanced Warfare's multiplayer (aw_unlock_all.cpp): what
// the switch says, and which rows of mp/statstable.csv are put in the
// player's inventory.
#include <cstdint>
#include <cstring>

namespace awunlock
{
    // On unless the switch is exactly "0": unset and empty are on, as in
    // every title.
    inline bool Enabled(const char* text)
    {
        return !(text && text[0] == '0' && text[1] == 0);
    }

    // The kind the title gives an item of the inventory, by where the table
    // says it comes from (column 0x34; sub_82490598): 1 a supply drop, 3 a
    // purchase or a gift, 4 a challenge. 0: the row is not put there. A row
    // with no source is not kept in the inventory at all (the unlock table
    // decides it), and one that is not a thing to carry or wear (column 2
    // empty or "feature": double XP, the supply drop roll) starts its effect
    // when it is owned.
    inline uint32_t InventoryKind(const char* source, const char* what)
    {
        if (!source || !what || !*what || std::strcmp(what, "feature") == 0) return 0;
        if (std::strcmp(source, "loot") == 0) return 1;
        if (std::strcmp(source, "entitlement") == 0) return 3;
        if (std::strcmp(source, "challenge") == 0) return 4;
        return 0;
    }

    // Exo Survival's table of map tiers, whose second column is the waves a
    // tier needs.
    inline constexpr char kSurvivalTiers[] = "mp/survival_level_groups.csv";
}
