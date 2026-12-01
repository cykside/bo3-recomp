// MW2_UNLOCK_ALL in Advanced Warfare's multiplayer (runtime/aw_unlock_items.h):
// which rows of mp/statstable.csv go in the player's inventory. The rows are
// the disc's, as read from a running game.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "runtime/aw_unlock_items.h"

#include <cassert>
#include <cstdio>

using namespace awunlock;

int main()
{
    // ---- the inventory -----------------------------------------------------
    assert(InventoryKind("loot", "weapon_assault") == 1);       // AK12 - Fluted (0x100003C)
    assert(InventoryKind("loot", "costume") == 1);              // Atlas Engineer Knee Pads
    assert(InventoryKind("entitlement", "weapon_beam") == 3);   // EM1 - Gold
    assert(InventoryKind("entitlement", "weapon_reticle") == 3);
    assert(InventoryKind("challenge", "weapon_smg") == 4);      // the SN6 of row 115 (0x1000054)

    // Not things: owning one starts it.
    assert(InventoryKind("loot", "feature") == 0);              // MP_DOUBLEXP_LOOT (0x100018E)
    assert(InventoryKind("entitlement", "feature") == 0);       // LOOT_ROLL (0x100019D)
    assert(InventoryKind("entitlement", "") == 0);              // DOUBLEXP (0x100018C)

    // The rows the unlock table decides, and the table's own first row.
    assert(InventoryKind("", "weapon_assault") == 0);
    assert(InventoryKind("zz52", "c2") == 0);
    assert(InventoryKind("Loot", "costume") == 0);              // the title compares the case too
    assert(InventoryKind(nullptr, "costume") == 0);
    assert(InventoryKind("loot", nullptr) == 0);

    // ---- the custom classes: a set for each setting of the switch ----------
    assert(ClassesOf(0x1D5) && ClassesOf(0x1D5)->offset == 19835 && ClassesOf(0x1D5)->size == 2560);
    assert(ClassesOf(0x1D6) && ClassesOf(0x1D6)->offset == 19908);
    assert(!ClassesOf(0) && !ClassesOf(0x1D7));
    {
        using Bytes = std::vector<uint8_t>;
        const Bytes unlocked{ 1, 2, 3, 4 }, emptied{ 1, 0, 3, 4 }, earned{ 1, 9, 3, 4 };
        ClassSets sets;                         // nothing kept: the switch was on
        Bytes classes = unlocked;
        assert(!SwitchClasses(sets, classes, true) && classes == unlocked && sets.on.empty() && sets.off.empty());

        // Off for the first time: the classes stay for the title to go through,
        // and are kept as the set made with the switch on.
        assert(!SwitchClasses(sets, classes, false) && classes == unlocked);
        assert(!sets.lastOn && sets.on == unlocked && sets.off.empty());
        // The title wrote nothing before it ended, and the switch is still off:
        // the same again, with nothing lost.
        assert(!SwitchClasses(sets, classes, false) && classes == unlocked && sets.on == unlocked && sets.off.empty());
        // ... or it is on again: nothing to change.
        ClassSets back = sets;
        Bytes same = unlocked;
        assert(!SwitchClasses(back, same, true) && same == unlocked && back.lastOn);

        // The title emptied a slot and the player filled it; still off: his.
        classes = earned;
        assert(!SwitchClasses(sets, classes, false) && classes == earned);
        // On again: the classes made with everything unlocked are back, and
        // the ones made with the switch off are kept.
        assert(SwitchClasses(sets, classes, true) && classes == unlocked);
        assert(sets.lastOn && sets.off == earned && sets.on == unlocked);
        // Changed with the switch on, then off: the off set is back as it was.
        const Bytes changed{ 7, 7, 7, 7 };
        classes = changed;
        assert(SwitchClasses(sets, classes, false) && classes == earned && sets.on == changed);
        // That change never reached the stats (they still hold the on set)
        // and the switch is still off: made again.
        classes = changed;
        assert(SwitchClasses(sets, classes, false) && classes == earned && sets.on == changed && sets.off == earned);
        // A set of another size (another version's stats) is never put in.
        ClassSets odd;
        odd.lastOn = false;
        odd.on = { 1, 2 };
        classes = emptied;
        assert(!SwitchClasses(odd, classes, true) && classes == emptied && odd.off == emptied);

        // The file the sets are kept in.
        const Bytes file = EncodeClassSets(sets, 0x1D6, 4);
        assert(file.size() == 16 + 8 && file[0] == 'A' && file[4] == 0xD6 && file[5] == 0x01 && file[12] == 6);
        ClassSets read;
        assert(DecodeClassSets(file, 0x1D6, 4, read) && !read.lastOn && read.on == changed && read.off == earned);
        assert(!DecodeClassSets(file, 0x1D5, 4, read));            // the disc's stats are not the update's
        assert(!DecodeClassSets(file, 0x1D6, 2560, read));
        assert(!DecodeClassSets(Bytes(file.begin(), file.end() - 1), 0x1D6, 4, read));
        assert(!DecodeClassSets({}, 0x1D6, 4, read));
        ClassSets none;
        const Bytes bare = EncodeClassSets(none, 0x1D5, 2560);
        assert(bare.size() == 16 && bare[12] == 1 && DecodeClassSets(bare, 0x1D5, 2560, read) && read.lastOn && read.on.empty());
    }

    // ---- Ghosts: what squad points buy --------------------------------------
    // The questions are a running game's (a new profile under Xbox LIVE).
    assert(kSquadBought == 2);      // what the starting loadout's rifle reads
    assert(SquadPurchase("0 0 \"squadMembers\" 0 \"challengeState\" \"ch_ak12_purchase\""));
    assert(SquadPurchase("0 0 \"squadMembers\" 9 \"challengeState\" \"ch_honeybadger_purchase\""));
    // The player's own challenges, a member's other data and the points.
    assert(!SquadPurchase("0 0 \"challengeState\" \"ch_grip\""));
    assert(!SquadPurchase("0 0 \"challengeState\" \"ch_ak12_purchase\""));
    assert(!SquadPurchase("0 0 \"squadMembers\" 0 \"challengeState\" \"ch_mvp_tdm\""));
    assert(!SquadPurchase("0 0 \"squadMembers\" 0 \"challengeProgress\" \"ch_ak12_purchase\""));
    assert(!SquadPurchase("0 0 \"squadMembers\" 0 \"challengeState\" \"ch_ak12_purchase\" \"x\""));
    assert(!SquadPurchase("0 0 \"squadMembers\" 0 \"inUse\""));
    assert(!SquadPurchase("0 0 \"unlockPoints\""));
    assert(!SquadPurchase("") && !SquadPurchase("_purchase\""));
    // ---- Ghosts: the squad members ------------------------------------------
    assert(kSquadMembers == 10);
    assert(SquadMemberInUse("0 0 \"squadMembers\" 0 \"inUse\"") == 0);
    assert(SquadMemberInUse("0 0 \"squadMembers\" 9 \"inUse\"") == 9);
    // No such member, a member's other data, a longer path, no number.
    assert(SquadMemberInUse("0 0 \"squadMembers\" 10 \"inUse\"") == -1);
    assert(SquadMemberInUse("0 0 \"squadMembers\" 1 \"squadMemXP\"") == -1);
    assert(SquadMemberInUse("0 0 \"squadMembers\" 1 \"inUse\" 0") == -1);
    assert(SquadMemberInUse("0 0 \"squadMembers\" \"inUse\"") == -1);
    assert(SquadMemberInUse("0 0 \"squadMembers\" 1") == -1);
    assert(SquadMemberInUse("0 0 \"inUse\"") == -1 && SquadMemberInUse("") == -1);
    assert(SquadMemberInUse("0 0 \"squadMembers\" 1 \"challengeState\" \"ch_ak12_purchase\"") == -1);

    std::puts("aw_unlock_items: ok");
    return 0;
}
