// MW2_UNLOCK_ALL in Advanced Warfare's multiplayer (runtime/aw_unlock_items.h):
// when the switch is on, and which rows of mp/statstable.csv go in the
// player's inventory. The rows are the disc's, as read from a running game.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "runtime/aw_unlock_items.h"

#include <cassert>
#include <cstdio>

using namespace awunlock;

int main()
{
    // ---- the switch: on unless it is exactly "0" ---------------------------
    assert(Enabled(nullptr));       // unset
    assert(Enabled(""));            // set to nothing
    assert(Enabled("1"));
    assert(Enabled("00"));          // not the word for off
    assert(Enabled("off"));
    assert(!Enabled("0"));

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

    std::puts("aw_unlock_items: ok");
    return 0;
}
