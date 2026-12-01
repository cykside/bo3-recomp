#pragma once
// MW2_UNLOCK_ALL for Advanced Warfare's multiplayer (aw_unlock_all.cpp; the
// switch itself is unlock_switch.h): which rows of mp/statstable.csv are put
// in the player's inventory.
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace awunlock
{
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

    // The custom classes in the stats (the file "mpdata" is the stats behind a
    // checksum, deflated): twenty of 128 bytes, the array the menus call
    // customClasses, by the version in the stats' first word. From the
    // title's own layout (mp/playerdata.def, read where the title has it).
    struct ClassRegion { uint32_t version, offset, size; };
    inline constexpr ClassRegion kClassRegions[] = {
        { 0x1D5, 19835, 2560 },     // the disc
        { 0x1D6, 19908, 2560 },     // title update 17
    };
    inline const ClassRegion* ClassesOf(uint32_t version)
    {
        for (const ClassRegion& one : kClassRegions)
            if (one.version == version) return &one;
        return nullptr;
    }

    // The player has two sets of custom classes, one made with the switch on
    // and one with it off, so that turning it off does not cost him the
    // classes he built with everything unlocked: with the switch off the
    // title's menus empty every slot that holds an item he has not earned.
    // The stats hold the set of the switch as it last was; the other is kept
    // beside them.
    struct ClassSets
    {
        bool lastOn = true;
        std::vector<uint8_t> on, off;   // empty: none kept yet
    };

    // The stats' classes when the switch is `on`: `classes` is what the
    // stats hold now, and is replaced by the set of this setting when the
    // switch has changed since the stats were written; true when it was.
    // The classes replaced become the other setting's set. A change that
    // never reached the stats (the title wrote none before it ended) shows
    // as the stats still holding the other setting's set, and is made again.
    inline bool SwitchClasses(ClassSets& sets, std::vector<uint8_t>& classes, bool on)
    {
        bool holds = sets.lastOn;
        const std::vector<uint8_t>& other = holds ? sets.off : sets.on;
        if (other == classes) holds = !holds;
        sets.lastOn = on;
        if (holds == on) return false;
        (holds ? sets.on : sets.off) = classes;
        const std::vector<uint8_t>& mine = on ? sets.on : sets.off;
        if (mine.size() != classes.size() || mine == classes) return false;
        classes = mine;
        return true;
    }

    // The sets as a file: "AWC1", the stats' version, a set's size, which
    // are there (1 the switch was last on, 2 the set made with it on, 4 the
    // one made with it off), then the sets. Little endian.
    inline std::vector<uint8_t> EncodeClassSets(const ClassSets& sets, uint32_t version, uint32_t size)
    {
        const uint32_t flags = (sets.lastOn ? 1u : 0u) | (sets.on.size() == size ? 2u : 0u) | (sets.off.size() == size ? 4u : 0u);
        std::vector<uint8_t> out{ 'A', 'W', 'C', '1' };
        for (const uint32_t word : { version, size, flags })
            for (int shift = 0; shift < 32; shift += 8) out.push_back(uint8_t(word >> shift));
        if (flags & 2) out.insert(out.end(), sets.on.begin(), sets.on.end());
        if (flags & 4) out.insert(out.end(), sets.off.begin(), sets.off.end());
        return out;
    }

    // False for a file that is not the sets of these stats (another version's,
    // or cut short): there are none kept then.
    inline bool DecodeClassSets(const std::vector<uint8_t>& file, uint32_t version, uint32_t size, ClassSets& sets)
    {
        if (file.size() < 16 || std::memcmp(file.data(), "AWC1", 4) != 0) return false;
        uint32_t words[3];
        for (int i = 0; i < 3; i++)
            words[i] = uint32_t(file[4 + i * 4]) | uint32_t(file[5 + i * 4]) << 8 | uint32_t(file[6 + i * 4]) << 16 | uint32_t(file[7 + i * 4]) << 24;
        const uint32_t flags = words[2];
        const size_t count = ((flags & 2) ? 1 : 0) + ((flags & 4) ? 1 : 0);
        if (words[0] != version || words[1] != size || (flags & ~7u) || file.size() != 16 + count * size_t(size)) return false;
        ClassSets read;
        read.lastOn = (flags & 1) != 0;
        auto at = file.begin() + 16;
        if (flags & 2) { read.on.assign(at, at + size); at += size; }
        if (flags & 4) read.off.assign(at, at + size);
        sets = read;
        return true;
    }

    // Ghosts: what a squad member has bought with squad points. A purchase is
    // a challenge of the member's, "ch_<item>_purchase", whose state the
    // menus read from the player's data (squadMembers, the member,
    // challengeState, the challenge): 0 not bought, kSquadBought bought.
    // `asked` is the question as aw_unlock_all.cpp writes it, the path's
    // words in quotes.
    inline constexpr int kSquadBought = 2;
    inline bool SquadPurchase(const std::string& asked)
    {
        static constexpr char kEnd[] = "_purchase\"";
        const size_t end = sizeof kEnd - 1;
        if (asked.size() < end || asked.compare(asked.size() - end, end, kEnd) != 0) return false;
        const size_t members = asked.find("\"squadMembers\" ");
        const size_t state = asked.find(" \"challengeState\" \"ch_");
        return members != std::string::npos && state != std::string::npos && members < state
            && asked.find('"', state + 22) == asked.size() - 1;
    }

    // The ten squad members: the first is the player's from his first run,
    // each of the others costs squad points, and the menus read whether one
    // is his from the player's data (squadMembers, the member, inUse). The
    // member asked about, or -1 for any other question.
    inline constexpr int kSquadMembers = 10;
    inline int SquadMemberInUse(const std::string& asked)
    {
        static constexpr char kStart[] = "\"squadMembers\" ";
        static constexpr char kEnd[] = " \"inUse\"";
        const size_t start = asked.find(kStart);
        if (start == std::string::npos) return -1;
        size_t at = start + sizeof kStart - 1;
        int member = 0, digits = 0;
        for (; at < asked.size() && asked[at] >= '0' && asked[at] <= '9' && digits < 3; at++, digits++)
            member = member * 10 + (asked[at] - '0');
        if (!digits || member >= kSquadMembers || asked.compare(at, std::string::npos, kEnd) != 0) return -1;
        return member;
    }
}
