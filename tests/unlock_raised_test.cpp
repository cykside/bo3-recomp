// A progress value the menus read raised while what is saved stays the
// player's (runtime/unlock_raised.h), against a stand-in for a title that
// keeps the value where its menus read it:
//
//   * the menus read the unlocked value, the save holds what was earned;
//   * a mission that ends with everything unlocked is recorded as it would be
//     without: the script asks how far the player is, is told the truth, and
//     its write is what the player has from then on;
//   * a mission before the furthest one records nothing;
//   * the title's own "unlock everything", a write of the very value the
//     menus already read, is kept (a title drops a write that changes
//     nothing);
//   * a player beyond the unlocked value is shown as he is;
//   * a flag (0 or 1) follows the same rule.
#include "unlock_raised.h"

#include <cstdio>
#include <string>

namespace
{
    int g_failures = 0;
    int g_checks = 0;

    void Check(bool ok, const std::string& what)
    {
        g_checks++;
        if (ok) return;
        g_failures++;
        std::fprintf(stderr, "FAIL: %s\n", what.c_str());
    }

    // The title: one value, read by the menus where it lives, written through
    // a setter that takes a write of the value already there as no write, and
    // copied to the save.
    struct Title
    {
        int32_t live = 0;
        int32_t saved = 0;
        int writes = 0;
        unlock::Raised book;

        auto Get() { return [this] { return live; }; }
        auto Set() { return [this](int32_t value) { live = value; }; }

        Title(int32_t inProfile, int32_t unlocked)
        {
            live = saved = inProfile;
            book.unlocked = unlocked;
            book.Found(Get(), Set());
        }

        int32_t MenusRead() const { return live; }

        void TitleWrites(int32_t value)
        {
            book.Written(Get(), Set(), [&] {
                if (live == value) return;
                live = value;
                writes++;
            });
        }

        int32_t ScriptReads()
        {
            int32_t seen = 0;
            book.ReadAsEarned(Set(), [&] { seen = live; });
            return seen;
        }

        void Save()
        {
            book.ReadAsEarned(Set(), [&] { saved = live; });
        }

        // A level's script as its mission ends: the furthest mission is
        // raised to the one after this, never lowered.
        void MissionEnds(int32_t index)
        {
            if (ScriptReads() < index + 1) TitleWrites(index + 1);
            Save();
        }
    };

    void TheMenusReadUnlockedAndTheSaveKeepsWhatWasEarned()
    {
        Title title(0, 30);
        Check(title.MenusRead() == 30, "a new player's menus read the unlocked value");
        title.Save();
        Check(title.saved == 0, "a new player's save holds nothing earned");
        Check(title.MenusRead() == 30, "the menus read the unlocked value after a save too");
    }

    void AMissionFinishedIsRecordedAsWithoutTheSwitch()
    {
        Title title(0, 30);
        title.MissionEnds(3);
        Check(title.saved == 4, "ending the fourth mission as a new player saves 4, not 30 and not 0");
        Check(title.MenusRead() == 30, "the menus still read the unlocked value");
        Check(title.book.earned == 4, "what the player has is 4");

        title.MissionEnds(1);
        Check(title.saved == 4 && title.writes == 1, "ending an earlier mission records nothing");

        title.MissionEnds(4);
        Check(title.saved == 5, "ending the next mission saves 5");

        // The same profile, the switch off: no book, the title alone.
        int32_t live = title.saved;
        if (live < 5 + 1) live = 5 + 1;
        Title again(live, 30);
        Check(again.book.earned == 6 && again.MenusRead() == 30, "a later run starts from what was saved");
    }

    void TheTitlesOwnUnlockIsKept()
    {
        Title title(2, 30);
        title.TitleWrites(30);
        title.Save();
        Check(title.saved == 30, "a write of the value the menus already read is recorded");
        Check(title.writes == 1, "and reached the title as a write");
    }

    void APlayerBeyondTheUnlockedValueIsShownAsHeIs()
    {
        Title title(31, 30);
        Check(title.MenusRead() == 31, "a value above the unlocked one is not lowered");
        title.TitleWrites(32);
        title.Save();
        Check(title.MenusRead() == 32 && title.saved == 32, "and follows the title's writes");
    }

    void AFlagFollowsTheSameRule()
    {
        Title title(0, 1);
        Check(title.MenusRead() == 1 && title.ScriptReads() == 0, "an unearned flag reads 1 in the menus, 0 to a script");
        title.Save();
        Check(title.saved == 0, "an unearned flag is saved as 0");
        title.TitleWrites(1);
        title.Save();
        Check(title.saved == 1, "a flag the title sets is saved as 1");
        title.TitleWrites(0);
        Check(title.book.earned == 0 && title.MenusRead() == 1, "a flag the title clears is the player's 0, read as 1");
    }
}

int main()
{
    TheMenusReadUnlockedAndTheSaveKeepsWhatWasEarned();
    AMissionFinishedIsRecordedAsWithoutTheSwitch();
    TheTitlesOwnUnlockIsKept();
    APlayerBeyondTheUnlockedValueIsShownAsHeIs();
    AFlagFollowsTheSameRule();

    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
