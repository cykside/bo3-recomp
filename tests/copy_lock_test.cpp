// Which running copy of a save folder a copy is (runtime/online/copy_lock.h).
//
// The player's XUIDs are built from the folder's profile plus this number, and
// everything saved for the player is filed under them. The number used to be
// counted over the whole machine, so a game started while any other game was
// running saved as another player than the one it loads as when started
// alone. What these check is that it depends on the folder and nothing else:
//
//   * a copy alone in its folder is the first, and is the first again in the
//     next run;
//   * a copy running from another folder changes nothing;
//   * a second copy of the same folder is a second player, a third a third;
//   * a number is free again as soon as its copy ends, and is the lowest free
//     one;
//   * a folder that cannot be made holds no lock, and the copy is the first.
//
// It needs no game files and writes only under a temporary directory of its
// own.
#include "online/copy_lock.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

namespace fs = std::filesystem;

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

    void ACopyAloneIsAlwaysTheFirst(const fs::path& dir)
    {
        const fs::path saves = dir / "alone" / "saves";   // not made yet: a first run
        {
            const online::CopyLock first(saves);
            Check(first.Number() == 0, "the first run of a folder is copy 0");
        }
        const online::CopyLock again(saves);
        Check(again.Number() == 0, "the next run of the same folder is copy 0 again");
    }

    // The bug: another game running on the machine made this one a second player.
    void AnotherFoldersCopyChangesNothing(const fs::path& dir)
    {
        const online::CopyLock other(dir / "other game" / "saves");
        const online::CopyLock otherToo(dir / "other game" / "saves");
        Check(other.Number() == 0 && otherToo.Number() == 1, "two copies of another folder are its copies 0 and 1");
        const online::CopyLock mine(dir / "this game" / "saves");
        Check(mine.Number() == 0, "a copy alone in its folder is copy 0 while two copies of another folder run");
    }

    void CopiesOfOneFolderAreDifferentPlayers(const fs::path& dir)
    {
        const fs::path saves = dir / "shared";
        auto first = std::make_unique<online::CopyLock>(saves);
        auto second = std::make_unique<online::CopyLock>(saves);
        auto third = std::make_unique<online::CopyLock>(saves);
        Check(first->Number() == 0 && second->Number() == 1 && third->Number() == 2,
              "three copies of one folder are copies 0, 1 and 2");

        second.reset();
        const online::CopyLock next(saves);
        Check(next.Number() == 1, "the number of a copy that ended is the next copy's");

        first.reset();
        const online::CopyLock lowest(saves);
        Check(lowest.Number() == 0, "the lowest free number is taken first");
        Check(third->Number() == 2, "a running copy keeps its number while others come and go");
    }

    void AFolderThatCannotBeMadeIsTheFirstCopy(const fs::path& dir)
    {
        const fs::path file = dir / "a file";
        std::ofstream(file) << "not a folder";
        const online::CopyLock under(file / "saves");
        Check(under.Number() == 0, "with nowhere to hold a lock the copy is copy 0");
        const online::CopyLock underToo(file / "saves");
        Check(underToo.Number() == 0, "and so is another: no count is made up");
    }
}

int main()
{
    std::error_code ec;
    const fs::path dir = fs::temp_directory_path(ec) / "mw2_copy_lock_test";
    fs::remove_all(dir, ec);
    if (!fs::create_directories(dir, ec))
    {
        std::fprintf(stderr, "cannot make %s: %s\n", dir.string().c_str(), ec.message().c_str());
        return 2;
    }

    ACopyAloneIsAlwaysTheFirst(dir);
    AnotherFoldersCopyChangesNothing(dir);
    CopiesOfOneFolderAreDifferentPlayers(dir);
    AFolderThatCannotBeMadeIsTheFirstCopy(dir);

    fs::remove_all(dir, ec);

    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
