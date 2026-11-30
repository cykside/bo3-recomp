// What the IW3 engine's menus read while everything is unlocked
// (runtime/iw3_unlocks.h, MW2_UNLOCK_ALL): never less than the player has,
// nothing outside the unlock stats, and no write that would keep an item
// unlocked once the switch is off.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "runtime/iw3_unlocks.h"

#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace iw3unlocks;

int main()
{
    // ---- weapons: itself, its attachments and its camouflages --------------
    // A locked weapon reads with every unlock bit, gold (8192) among them,
    // and no "new" mark.
    assert(AnswerStat(3020, 0) == 0xFFFF);
    assert(AnswerStat(3020, 0) & 8192);
    assert((AnswerStat(3020, 0) & 0xFFFF0000u) == 0);
    // What the player earned stays, its "new" marks too.
    assert(AnswerStat(3020, 0x00210321) == 0x0021FFFF);
    assert(AnswerStat(3000, 9) == 0xFFFF);
    assert(AnswerStat(3149, 0) == 0xFFFF);
    // The stats beside the weapons' are left alone.
    assert(AnswerStat(2999, 0) == 0);
    assert(AnswerStat(3150, 7) == 7);

    // ---- perks and features: 1 for a locked one, the player's own otherwise
    assert(AnswerStat(150, 0) == 1);
    assert(AnswerStat(199, 0) == 1);
    assert(AnswerStat(160, 2) == 2);   // newly unlocked stays new
    assert(AnswerStat(160, 1) == 1);
    assert(AnswerStat(260, 0) == 1);   // Create a Class
    assert(AnswerStat(257, 0) == 1 && AnswerStat(264, 0) == 1);
    // The custom classes (200 to 249), the rank, the experience and the
    // prestige are the player's.
    assert(AnswerStat(201, 0) == 0 && AnswerStat(209, 6) == 6);
    assert(AnswerStat(252, 0) == 0 && AnswerStat(2301, 0) == 0 && AnswerStat(2326, 0) == 0);
    assert(AnswerStat(149, 0) == 0 && AnswerStat(200, 0) == 0 && AnswerStat(256, 0) == 0 && AnswerStat(265, 0) == 0);

    // ---- the one write that is dropped --------------------------------------
    // A menu takes the "new" mark off what it shows: 1 over the 2 of an item
    // the player unlocked goes through, 1 over the 0 of a locked one does not.
    {
        MenuWrites menu;
        assert(menu.Drops(260, 0, 1));
        assert(menu.Drops(165, 0, 1));
        assert(menu.Drops(165, 0, 1));   // and not the second time either
        assert(!menu.Drops(260, 2, 1));
        assert(!menu.Drops(260, 1, 1));
        // The rank script's unlock (a 2) and every other stat go through.
        assert(!menu.Drops(260, 0, 2));
        assert(!menu.Drops(165, 0, 2));
        assert(!menu.Drops(200, 0, 1));
        assert(!menu.Drops(201, 0, 1));
        assert(!menu.Drops(3020, 0, 1));
    }
    // The menus write twice, the stat without its "new" bit and then 1. An
    // item the player unlocked (2) is left seen (1), not locked.
    {
        MenuWrites menu;
        assert(!menu.Drops(187, 2, 0));
        assert(!menu.Drops(187, 0, 1));
        // One already seen: 1 and 1.
        assert(!menu.Drops(182, 1, 1));
        assert(!menu.Drops(182, 1, 1));
        // A locked one: its 0 is what it holds, and the 1 is dropped.
        assert(!menu.Drops(186, 0, 0));
        assert(menu.Drops(186, 0, 1));
        // The 0 over one item says nothing of another, nor of a later write
        // of the same one once another write, or the title's own, came between.
        assert(!menu.Drops(187, 2, 0));
        assert(menu.Drops(186, 0, 1));
        assert(!menu.Drops(187, 2, 0));
        assert(!menu.Drops(201, 0, 5));
        assert(menu.Drops(187, 0, 1));
        assert(!menu.Drops(187, 2, 0));
        menu.Forget();
        assert(menu.Drops(187, 0, 1));
    }

    // ---- the campaign's dvars ----------------------------------------------
    assert(AnswerDvar(kCod4Campaign, "mis_01", 0) == 20);
    assert(AnswerDvar(kCod4Campaign, "mis_01", 7) == 20);
    assert(AnswerDvar(kCod4Campaign, "mis_01", 20) == 20);
    assert(AnswerDvar(kCod4Campaign, "cheat_points", 3) == 30);
    assert(AnswerDvar(kCod4Campaign, "cheat_points", 30) == 30);
    // Another dvar, and a name that only begins like one, are as they are.
    assert(AnswerDvar(kCod4Campaign, "mis_difficulty", 2) == 2);
    assert(AnswerDvar(kCod4Campaign, "mis_011", 2) == 2);
    assert(AnswerDvar(kCod4Campaign, "", 5) == 5);

    std::puts("iw3 unlocks: ok");
    return 0;
}
