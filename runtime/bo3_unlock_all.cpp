// MW2_UNLOCK_ALL (on unless it is "0"): every item of Black Ops III's
// multiplayer and zombies reads as unlocked, as mw3_unlock_all.cpp does for
// Modern Warfare 3. Nothing is written to the statistics: the title's own
// answer to "is everything unlocked" is replaced, and the rank, the unlock
// tokens and the challenges stay what the player earned, so with the switch
// off the menus show what was earned again.
//
// The title has that answer for the modes where it unlocks everything
// itself, and every check of an item, an attachment or a weapon option asks
// it first (title.h, T_Unlock_AllItemsUnlocked): the menus' (the Lua
// IsItemLocked, IsItemPurchased, GetItemAttachmentLocked,
// GetItemOptionLocked, AreAllItemsUnlocked), the cost of an item in unlock
// tokens, and the script's isItemLocked, which is how a match takes a class.
// So a class made with the switch on is one the title would have taken in
// such a mode, and it is checked by whoever hosts with the same answer.
#include <ppc_recomp_shared.h>
#include "title.h"
#include "log.h"

#include <cstdlib>

#if defined(BO3_TITLE) && defined(T_Unlock_AllItemsUnlocked)

namespace
{
    // The switch every title shares: on unless it is exactly "0".
    bool UnlockAll()
    {
        static const bool on = [] {
            const char* text = std::getenv("MW2_UNLOCK_ALL");
            const bool value = !(text && text[0] == '0' && text[1] == 0);
            if (value) LOGI("unlock: MW2_UNLOCK_ALL: every item reads as unlocked; the statistics are not changed");
            else LOGI("unlock: MW2_UNLOCK_ALL=0: items are unlocked as they are earned");
            return value;
        }();
        return on;
    }
}

GUEST_HOOK(T_Unlock_AllItemsUnlocked)
{
    if (!UnlockAll()) { GUEST_ORIG(T_Unlock_AllItemsUnlocked)(ctx, base); return; }
    ctx.r3.u64 = 1;
}

#endif
