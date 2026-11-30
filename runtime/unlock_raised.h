#pragma once
// A number of the player's progress that the menus read raised to its
// unlocked value while what is saved stays what the player has: for a title
// whose menus read the value where it lives, so that an answer cannot be
// replaced and the value itself has to be raised (docs/unlocks.md).
//
// The rule, with `get` and `set` reaching the live value:
//   - between the title's own reads and writes it holds Shown(), the larger of
//     what the player has and the unlocked value;
//   - a write by the title is made against what the player has, and what it
//     leaves is what the player has from then on. A title takes a write of the
//     value already there as no write, so a write of the unlocked value over
//     the raised one would otherwise be lost: the player who really earns
//     everything would keep nothing;
//   - a read that decides what is recorded (a script asking how far the player
//     is before it writes that a mission ended, the profile being written)
//     sees what the player has.
#include <cstdint>

namespace unlock
{
    struct Raised
    {
        int32_t unlocked = 0;
        int32_t earned = 0;

        int32_t Shown() const { return earned < unlocked ? unlocked : earned; }

        // The live value as it is found: what it holds is the player's.
        template <class Get, class Set>
        void Found(Get&& get, Set&& set)
        {
            earned = get();
            set(Shown());
        }

        // `write` is the title's own write of the live value.
        template <class Get, class Set, class Write>
        void Written(Get&& get, Set&& set, Write&& write)
        {
            set(earned);
            write();
            earned = get();
            set(Shown());
        }

        // `read` is a read of the live value that is to see what the player has.
        template <class Set, class Read>
        void ReadAsEarned(Set&& set, Read&& read)
        {
            set(earned);
            read();
            set(Shown());
        }
    };
}
