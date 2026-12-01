"""A game that is not released stays out of the mirrors (tools/release/release.py: public_text, public_message,
hidden_from, filter_private, unreleased_problems; docs/android-releases.md, Games that are not released).

The marks are tried on made-up text. Then, where tools/release/unreleased.json names such a game (no mirror has
the file, so there this part is passed over), the checkout's HEAD is filtered as `sync` filters the private
branch, into a repository made for it, and the whole filtered history is looked through: no path of the game,
no commit message and no text file that names it, no mark left. The same is done for the mirror of each game
that has one in unreleased.json: it has that game's files and lines and nothing of the others. And the
history the released games' mirrors share is what the tool before per-game mirrors made of the same commit,
commit for commit. No GitHub is reached."""
import fnmatch
import importlib.util
import io
import json
import os
import shutil
import stat
import subprocess
import sys
import tarfile
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/release"))
spec = importlib.util.spec_from_file_location("release", ROOT / "tools/release/release.py")
release = importlib.util.module_from_spec(spec)
spec.loader.exec_module(release)

AT = b"@"  # the marks are put together here, so that this file has none

# Every folder this run made, removed once more when the run ends however it ends, and then checked to be gone.
RUN_FOLDERS = []


def temporary(prefix):
    folder = tempfile.mkdtemp(prefix=prefix)
    RUN_FOLDERS.append(folder)
    return folder


def remove(folder):
    """The folder and everything in it, git's objects too: git makes them read-only, and Windows refuses to delete
    a read-only file, so a plain rmtree with ignore_errors left every filtered repository behind (~100 MB each)."""
    def writable(function, path, _):
        os.chmod(path, stat.S_IWRITE)
        function(path)

    if os.path.exists(folder):
        shutil.rmtree(folder, onexc=writable)


class TemporaryTest(unittest.TestCase):
    def test_a_repository_git_made_is_removed_whole(self):
        folder = temporary("unreleased-")
        git = lambda *args: release.run("git", "-c", "user.name=t", "-c", "user.email=t@t", *args, cwd=folder)  # noqa: E731
        git("init", "-q")
        Path(folder, "a.txt").write_text("a\n")
        git("add", "."), git("commit", "-q", "-m", "a"), git("gc", "-q")
        remove(folder)
        self.assertFalse(os.path.exists(folder))


def marked(text):
    return text.replace(b"{begin}", AT + b"private-begin").replace(b"{end}", AT + b"private-end").replace(
        b"{line}", AT + b"private-line").replace(b"{public}", AT + b"public:").replace(b"{public-of}", AT + b"public")


class MarksTest(unittest.TestCase):
    def test_a_region_is_taken_out_with_its_marks(self):
        text = marked(b"one\n    // {begin}\n    hidden();\n    // {end}\ntwo\n")
        self.assertEqual(release.public_text(text), b"one\ntwo\n")

    def test_every_comment_style(self):
        for begin, end in ((b"# {begin}", b"# {end}"), (b"<!-- {begin} -->", b"<!-- {end} -->"), (b"//{begin}", b"//{end}")):
            text = marked(b"a\n" + begin + b"\nx\n" + end + b"\nb\n")
            self.assertEqual(release.public_text(text), b"a\nb\n", begin)

    def test_a_marked_line_is_taken_out(self):
        text = marked(b"keep\nhidden = 1  # {line}\nvalue = 2 // {line}\r\nkeep too\n")
        self.assertEqual(release.public_text(text), b"keep\nkeep too\n")

    def test_the_public_line_stands_in_place_with_its_own_indentation_and_line_end(self):
        text = marked(b"if (a) {\n    // {begin}\n    b || c\n    // {end}\n    // {public}     b\r\n# {public} \n}\n")
        self.assertEqual(release.public_text(text), b"if (a) {\n    b\r\n\n}\n")

    def test_a_mark_inside_a_sentence_is_text(self):
        text = marked(b"# Lines between {begin} and {end} are private; {public} is not at the start here.\n")
        self.assertEqual(release.public_text(text), text)

    def test_marks_out_of_place_are_refused(self):
        for text in (b"// {begin}\nx\n", b"// {end}\n", b"// {begin}\n// {begin}\n// {end}\n// {end}\n"):
            with self.assertRaises(release.Refused):
                release.public_text(marked(text))

    def test_a_binary_file_and_a_file_without_marks_are_left(self):
        binary = marked(b"\0\1// {begin}\n")
        self.assertIs(release.public_text(binary), binary)
        self.assertEqual(release.public_text(b"plain\ntext"), b"plain\ntext")

    def test_the_release_tool_and_its_notes_have_no_mark_of_their_own(self):
        for name in ("tools/release/release.py", "docs/android-releases.md", "tests/release_unreleased_test.py"):
            data = (ROOT / name).read_bytes()
            self.assertEqual(release.public_text(data), data, name)


class MessageTest(unittest.TestCase):
    MENTION = "(?i)secret game"

    def test_a_message_that_names_no_such_game_is_left(self):
        self.assertEqual(release.public_message(b"Fix the menu\n\n- one\n", self.MENTION), b"Fix the menu\n\n- one\n")
        self.assertEqual(release.public_message(b"Secret Game\n", None), b"Secret Game\n")

    def test_one_that_does_is_replaced_by_its_public_part(self):
        message = b"secret game: bots\n\n- details of the Secret Game\n\nPublic: The timer fix\n\n- for every title\n"
        self.assertEqual(release.public_message(message, self.MENTION), b"The timer fix\n\n- for every title\n")

    def test_or_by_a_line_that_says_so(self):
        self.assertEqual(release.public_message(b"Secret Game runs\n", self.MENTION), release.NOT_RELEASED)

    def test_a_public_part_that_names_the_game_is_refused(self):
        with self.assertRaises(release.Refused):
            release.public_message(b"x\n\nPublic: the Secret Game's timer\n", self.MENTION)


def joined(*texts):
    """The names of the games that are not released, put together here (as with AT) so that this file, which the
    mirrors have, names none of them."""
    return [text.replace(b"|", b"") for text in texts]


class RealMentionTest(unittest.TestCase):
    """tools/release/unreleased.json's words for the games that are not released catch them in any case: a
    message naming one in capitals once passed the check, its rule having had only the lower case."""

    def setUp(self):
        path = ROOT / release.UNRELEASED
        if not path.exists():
            self.skipTest("no tools/release/unreleased.json: a mirror, or no game is held back")
        mention = release.hidden_from(json.loads(path.read_text(encoding="utf-8")))["mention"]
        if mention is None:
            self.skipTest("unreleased.json names no game: every game is released, no words to catch")
        self.mention = mention.encode()

    def test_every_case_of_a_name_is_caught(self):
        for text in joined(b"The G|hosts PC build links", b"MW3's and G|HOSTS' shaders", b"(MW2, MW3, g|hosts by the language)",
                           b"Call of Duty: G|hosts", b"title 4156|08FC", b"the I|W6 engine"):
            self.assertTrue(release.re.search(self.mention, text), text)

    def test_the_released_and_other_games_are_left(self):
        for text in (b"Black Ops II", b"Black Ops III", b"black ops 2", b"BO3 zombies", b"BO10", b"drawaway",
                     b"Call of Duty: Black Ops III", b"WaW zombies", b"waw", b"WAW", b"World at War",
                     b"The BO1 PC build links", b"Black Ops 1", b"black ops one", b"Call of Duty: Black Ops", b"Kino der Toten"):
            self.assertFalse(release.re.search(self.mention, text), text)


class MirrorMarksTest(unittest.TestCase):
    """Marks that name games: what the mirror that has some of them keeps."""
    TEXT = marked(b"head\n"
                  b"// {begin} alpha\nalpha only\n// {end}\n"
                  b"// {begin} beta\nbeta only\n// {end}\n"
                  b"// {begin}\nlist(alpha, beta)\n// {end}\n"
                  b"// {public}     list()\n"
                  b"// {public-of} alpha:     list(alpha)\n"
                  b"// {public-of} beta:     list(beta)\n"
                  b"x = alpha // {line} alpha\n"
                  b"// {public} x = none\n"
                  b"<!-- {begin} beta -->\n<p>beta</p>\n<!-- {end} -->\n"
                  b"<!-- {public-of} alpha: <p>alpha</p> -->\n"
                  b"tail\n")
    KNOWN = frozenset({"alpha", "beta"})

    def test_the_public_mirrors_have_none_of_them(self):
        self.assertEqual(release.public_text(self.TEXT, frozenset(), self.KNOWN),
                         b"head\n    list()\nx = none\ntail\n")

    def test_a_mirror_has_its_game_and_its_own_public_lines(self):
        self.assertEqual(release.public_text(self.TEXT, frozenset({"alpha"}), self.KNOWN),
                         b"head\nalpha only\n    list(alpha)\nx = alpha\n<p>alpha</p>\ntail\n")
        self.assertEqual(release.public_text(self.TEXT, frozenset({"beta"}), self.KNOWN),
                         b"head\nbeta only\n    list(beta)\nx = none\n<p>beta</p>\ntail\n")

    def test_a_mark_with_no_name_is_in_no_mirror(self):
        text = marked(b"// {begin}\nprivate\n// {end}\nkeep // {line}\n")
        for include in (frozenset(), frozenset({"alpha"}), self.KNOWN):
            self.assertEqual(release.public_text(text, include, self.KNOWN), b"")

    def test_a_region_that_names_two_games_is_in_the_mirror_that_has_both(self):
        text = marked(b"// {begin} alpha beta\nboth\n// {end}\n")
        self.assertEqual(release.public_text(text, frozenset({"alpha"}), self.KNOWN), b"")
        self.assertEqual(release.public_text(text, self.KNOWN, self.KNOWN), b"both\n")

    def test_a_released_game_asks_for_nothing_and_an_unknown_one_is_refused(self):
        released = release.RELEASED[0].encode()
        self.assertEqual(release.public_text(marked(b"// {begin} " + released + b"\nall\n// {end}\n"), frozenset(),
                                             self.KNOWN), b"all\n")
        with self.assertRaises(release.Refused):
            release.public_text(marked(b"// {begin} gamma\nx\n// {end}\n"), frozenset(), self.KNOWN)
        with self.assertRaises(release.Refused):
            release.public_text(marked(b"// {public-of} gamma: x\n"), frozenset(), self.KNOWN)


class HiddenTest(unittest.TestCase):
    SPEC = {"titles": {"alpha": {"paths": ["a/", "shared.c"], "globs": ["a*"], "mention": "Alpha",
                                 "data": {"paths": ["ad/"]}, "published": ["a/notes.md"]},
                       "beta": {"paths": ["b.txt", "shared.c"], "globs": [], "mention": "Beta",
                                "data": {"globs": ["ppc_b*"]}},
                       "gamma": {"paths": ["g.md"]}},
            "published": ["old.txt"]}

    def test_the_public_mirrors_leave_out_every_game(self):
        hidden = release.hidden_from(self.SPEC)
        self.assertEqual(sorted(set(hidden["paths"])), ["a/", "ad/", "b.txt", "g.md", "shared.c"])
        self.assertEqual(sorted(hidden["globs"]), ["a*", "ppc_b*"])
        self.assertEqual(hidden["mention"], "Alpha|Beta")
        self.assertEqual((hidden["include"], hidden["published"]), ([], ["old.txt"]))

    def test_a_mirror_keeps_its_game_and_what_it_shares_but_never_its_game_folders(self):
        hidden = release.hidden_from(self.SPEC, ("alpha",))
        self.assertEqual(sorted(hidden["paths"]), ["ad/", "b.txt", "g.md"])
        self.assertEqual(sorted(hidden["globs"]), ["ppc_b*"])
        self.assertEqual(hidden["mention"], "Beta")
        self.assertEqual(hidden["published"], ["old.txt", "a/notes.md"])
        self.assertEqual(release.hidden_from(self.SPEC, ("alpha", "beta"))["mention"], None)

    def test_a_game_it_does_not_have_is_refused_and_no_file_means_nothing(self):
        with self.assertRaises(release.Refused):
            release.hidden_from(self.SPEC, ("delta",))
        self.assertEqual(release.hidden_from({}), {})


def files_of(folder):
    return set(release.run("git", "ls-tree", "-r", "--name-only", "refilter", cwd=folder).splitlines())


def matches(path, paths, globs):
    return any(path == one or path.startswith(one.rstrip("/") + "/") for one in paths) or \
        any(fnmatch.fnmatchcase(path, glob) for glob in globs)


class FilteredHistoryTest(unittest.TestCase):
    # The private commit the released games' mirrors were last synced from with the tool before per-game mirrors.
    BASELINE = "d5438678fb116b0aa44e9a0e2d61f4ca3c4f32d5"

    @classmethod
    def setUpClass(cls):
        cls.spec = json.loads((ROOT / release.UNRELEASED).read_text()) if (ROOT / release.UNRELEASED).exists() else {}
        cls.filter_repo = not subprocess.run(["git", "filter-repo", "--version"], capture_output=True).returncode
        cls.head = release.run("git", "rev-parse", "HEAD", cwd=ROOT)
        cls.public = None

    def wanted(self):
        if not self.spec:
            self.skipTest("no tools/release/unreleased.json: a mirror, or no game is held back")
        if not self.filter_repo:
            self.skipTest("git filter-repo is not installed")

    def filtered(self, commit, include=(), module=release, cleanup=None):
        folder = temporary("unreleased-")
        (cleanup or self.addCleanup)(remove, folder)
        release.run("git", "init", "-q", folder)
        hidden = module.filter_private(folder, commit, ROOT, include) if include else \
            module.filter_private(folder, commit, ROOT)
        return folder, hidden

    def public_mirrors(self):
        """The released games' shared history of HEAD, filtered once for the tests that look at it."""
        if FilteredHistoryTest.public is None:
            FilteredHistoryTest.public = self.filtered(self.head, cleanup=type(self).addClassCleanup)
        return FilteredHistoryTest.public

    def test_a_dry_run_sync_of_this_checkout_has_nothing_of_a_game_that_is_not_released(self):
        self.wanted()
        folder, hidden = self.public_mirrors()
        self.assertEqual(hidden, release.hidden_from(self.spec))
        commits = int(release.run("git", "rev-list", "--count", "refilter", cwd=folder))
        files = files_of(folder)
        self.assertGreater(commits, 900)
        self.assertGreater(len(files), 1000)
        self.assertNotIn(release.UNRELEASED, files)
        self.assertFalse([name for name in files if matches(name, hidden["paths"], hidden["globs"])])
        self.assertEqual(release.unreleased_problems(folder, hidden), [])
        # The files that had marks are there still, as text that passes the project's own check of its tree.
        self.assertIn("runtime/title.h", files)
        print(f"filtered {self.head[:9]}: {commits} commits, {len(files)} files, nothing of {len(hidden['paths'])} "
              f"paths and no mention", file=sys.stderr)

    def test_the_released_games_mirrors_are_what_the_tool_before_made(self):
        """The commit the four mirrors were synced from, filtered by the release.py of that commit and by this one:
        the same commit, so the same history byte for byte, but for the files of the games released since, which
        the filter now keeps in all of history (World at War's go back before it); and a commit that only names
        marks is not in them, unless a mark of it names a game released since (its marks are then in every mirror,
        docs/android-releases.md)."""
        self.wanted()
        if subprocess.run(["git", "cat-file", "-e", self.BASELINE], cwd=ROOT).returncode:
            self.skipTest(f"{self.BASELINE[:9]} is not in this repository")
        before = Path(temporary("release-before-"))
        self.addCleanup(remove, before)
        archive = subprocess.run(["git", "archive", self.BASELINE, "tools"], cwd=ROOT, capture_output=True, check=True)
        tarfile.open(fileobj=io.BytesIO(archive.stdout)).extractall(before, filter="data")
        loader = importlib.util.spec_from_file_location("release_before", before / "tools/release/release.py")
        old = importlib.util.module_from_spec(loader)
        loader.loader.exec_module(old)
        old_folder, _ = self.filtered(self.BASELINE, module=old)
        made_before = release.run("git", "rev-parse", "refilter", cwd=old_folder)

        folder, _ = self.public_mirrors()
        commit_map = dict(line.split() for line in (Path(folder) / ".git/filter-repo/commit-map").read_text()
                          .splitlines()[1:])
        released_since = set(release.RELEASED) - set(old.GAMES)
        if not released_since:
            self.assertEqual(commit_map[self.BASELINE], made_before)
            self.assertEqual(release.run("git", "merge-base", "--is-ancestor", made_before, "refilter", cwd=folder,
                                         check=False), "")
        # What the baseline's unreleased.json held back for a game released since is all that may differ (its list
        # is one for all its games: each path or glob is the game's whose key it names, as waw/ and ppc_waw*); a file
        # of a game that is still not released fails.
        release.run("git", "fetch", "-q", "--no-tags", old_folder, f"{made_before}:refs/heads/before", cwd=folder)
        changed = release.run("git", "diff", "--name-only", made_before, commit_map[self.BASELINE],
                              cwd=folder).splitlines()
        held = json.loads(release.run("git", "show", f"{self.BASELINE}:{release.UNRELEASED}", cwd=ROOT))
        of_released = [[rule for rule in held[kind] if any(game in rule.lower() for game in released_since)]
                       for kind in ("paths", "globs")]
        self.assertEqual([name for name in changed if not matches(name, *of_released)], [])
        names = release.run("git", "log", "--format=%H", "--grep=^Marks name the game", f"{self.BASELINE}..HEAD",
                            cwd=ROOT).split()
        marks = release.re.compile(r"@(?:private-begin|private-line|public)((?: +[a-z][a-z0-9]*)*)")
        released = set(release.RELEASED)
        names = [commit for commit in names
                 if not any(set(found.split()) & released
                            for found in marks.findall(release.run("git", "show", "--format=", commit, cwd=ROOT)))]
        for commit in names:
            self.assertEqual(commit_map[commit], "0" * 40, f"{commit[:9]} changes the released games' mirrors")
        print(f"{self.BASELINE[:9]} -> {made_before[:9]} by both tools; {len(names)} commit(s) of marks not in "
              "the released games' mirrors", file=sys.stderr)

    def test_each_mirror_of_a_game_that_is_not_released_has_that_game_and_nothing_of_the_others(self):
        self.wanted()
        public_folder, _ = self.public_mirrors()
        public_files = files_of(public_folder)
        titles = {title: entry for title, entry in self.spec["titles"].items() if entry.get("mirror")}
        if not titles:
            self.skipTest("unreleased.json names no game: every game is released and has its mirror among GAMES")
        for title, entry in titles.items():
            with self.subTest(title):
                folder, hidden = self.filtered(self.head, (title,))
                files = files_of(folder)
                own = {name for name in files if matches(name, entry.get("paths", []), entry.get("globs", []))}
                private = set(release.run("git", "ls-tree", "-r", "--name-only", self.head, cwd=ROOT).splitlines())
                self.assertEqual(own, {name for name in private if matches(name, entry.get("paths", []),
                                                                             entry.get("globs", []))})
                # It has what the released games' mirrors have, and its own game's files besides.
                self.assertEqual(files - public_files, own)
                self.assertEqual(public_files - files, set())
                self.assertFalse([name for name in files if matches(name, hidden["paths"], hidden["globs"])])
                self.assertFalse([name for name in files if matches(name, release.TITLE_DATA[0], release.TITLE_DATA[1])])
                self.assertNotIn(release.UNRELEASED, files)
                # No other game's path, word or mark in its whole history.
                self.assertEqual(release.unreleased_problems(folder, hidden), [])
                release.run(sys.executable, "tools/check_no_game_files.py", cwd=folder)
                print(f"{title}'s mirror: {len(files)} files, {len(own)} of its own, nothing of the others",
                      file=sys.stderr)

    def test_the_check_finds_what_a_filter_would_leave(self):
        """unreleased_problems on a small history of its own: a name, a message, a text and a mark."""
        folder = temporary("unreleased-")
        self.addCleanup(remove, folder)
        git = lambda *args: release.run("git", "-c", "user.name=t", "-c", "user.email=t@t", *args, cwd=folder)  # noqa: E731
        git("init", "-q", "-b", "refilter")
        Path(folder, "a.txt").write_text("fine\n")
        git("add", "."), git("commit", "-q", "-m", "first")
        hidden = {"mention": "(?i)secret game", "published": ["old.txt"]}
        self.assertEqual(release.unreleased_problems(folder, hidden), [])
        first = git("rev-parse", "HEAD")
        Path(folder, "old.txt").write_text("the Secret Game, said before\n")
        Path(folder, "b.txt").write_text("one\nthe secret game\n")
        Path(folder, "c.txt").write_bytes(marked(b"# {begin}\n# {end}\n"))
        Path(folder, "secret game.txt").write_text("x\n")
        git("add", "."), git("commit", "-q", "-m", "Secret Game")
        bad = release.unreleased_problems(folder, hidden, first)
        self.assertEqual(len(bad), 4, bad)
        self.assertTrue(any("its message" in line for line in bad), bad)
        self.assertTrue(any(line.startswith("secret game.txt: its name") for line in bad), bad)
        self.assertTrue(any(line.startswith("b.txt:2") for line in bad), bad)
        self.assertTrue(any(line.startswith("c.txt") and "mark" in line for line in bad), bad)
        self.assertEqual(release.unreleased_problems(folder, {}), [])


class SmallHistory(unittest.TestCase):
    """A repository of its own with a branch refilter, its commits all made at one time."""

    def setUp(self):
        self.folder = temporary("published-")
        self.addCleanup(remove, self.folder)
        self.git("init", "-q", "-b", "refilter")

    def git(self, *args):
        environment = {**os.environ, "GIT_AUTHOR_DATE": "1700000000 -0600", "GIT_COMMITTER_DATE": "1700000000 -0600"}
        done = subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=self.folder,
                              capture_output=True, env=environment, check=True)
        return done.stdout.decode().strip()

    def commit(self, name, message):
        Path(self.folder, name).write_text(name + "\n")
        self.git("add", ".")
        self.git("commit", "-q", "-m", message)
        return self.git("rev-parse", "HEAD")


class OnPublishedTest(SmallHistory):
    """on_published: a filter that gives a pushed commit another message goes on from main as it was pushed."""

    def test_main_is_kept_and_what_follows_is_laid_on_it(self):
        first = self.commit("a", "first")
        self.commit("b", "names the Secret Game")
        self.git("checkout", "-q", "-b", "main", first)
        self.commit("b", "Work on a game that is not released.")
        main = self.commit("c", "third")
        self.git("checkout", "-q", "refilter")
        self.commit("c", "third")
        self.commit("d", "new")
        self.assertTrue(self.git("rev-list", "main", "^refilter"))
        tip, reworded = release.on_published(self.folder, main)
        self.assertEqual(reworded, 1)
        self.assertEqual(self.git("rev-parse", f"{tip}~1"), main)
        self.assertEqual(self.git("log", "-1", "--format=%B", tip), "new")
        self.assertEqual(self.git("rev-parse", f"{tip}^{{tree}}"), self.git("rev-parse", "refilter^{tree}"))

    def test_main_with_another_tree_is_not_reached(self):
        first = self.commit("a", "first")
        self.commit("b", "second")
        self.git("checkout", "-q", "-b", "main", first)
        main = self.commit("other", "second")
        self.git("checkout", "-q", "refilter")
        self.assertIsNone(release.on_published(self.folder, main))


class SquashTest(SmallHistory):
    """squash: a mirror in SQUASHED gets refilter's tree as one commit, never refilter's history."""

    def test_a_first_push_is_one_commit_of_its_own(self):
        self.commit("a", "names a private path")
        self.commit("b", "the tip")
        root = release.squash(self.folder, "")
        self.assertEqual(self.git("rev-list", "--count", root), "1")
        self.assertEqual(self.git("log", "-1", "--format=%B", root), "Initial commit")
        who = "--format=%an %ae %ad %cn %ce %cd"
        self.assertEqual(self.git("log", "-1", who, root), self.git("log", "-1", who, "refilter"))
        self.assertEqual(self.git("rev-parse", f"{root}^{{tree}}"), self.git("rev-parse", "refilter^{tree}"))

    def test_a_sync_is_one_commit_on_main_with_the_tips_message(self):
        self.commit("a", "first")
        main = release.squash(self.folder, "")
        self.commit("b", "second")
        self.commit("c", "third")
        tip = release.squash(self.folder, main)
        self.assertEqual(self.git("rev-list", "--parents", "-n", "1", tip).split(), [tip, main])
        self.assertEqual(self.git("log", "-1", "--format=%B", tip), "third")
        self.assertEqual(self.git("rev-parse", f"{tip}^{{tree}}"), self.git("rev-parse", "refilter^{tree}"))

    def test_the_same_tree_is_nothing_to_push(self):
        self.commit("a", "first")
        main = release.squash(self.folder, "")
        self.assertEqual(release.squash(self.folder, main), main)


if __name__ == "__main__":
    # A failure, an error or Ctrl-C (KeyboardInterrupt goes through the finally) still removes what the run made;
    # only a process killed from outside can leave a folder behind.
    try:
        result = unittest.main(exit=False).result
    finally:
        for folder in RUN_FOLDERS:
            try:
                remove(folder)
            except OSError as error:
                print(f"{folder}: {error}", file=sys.stderr)
    left = [folder for folder in RUN_FOLDERS if os.path.exists(folder)]
    if left:
        sys.exit(f"left behind: {left}")
    print(f"{len(RUN_FOLDERS)} temporary folders made and removed", file=sys.stderr)
    sys.exit(not result.wasSuccessful())
