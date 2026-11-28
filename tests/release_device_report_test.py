"""The device gates' report (tools/release/release.py, known_preexisting): a failed check is accepted only with its own
evidence and a 'known' entry that names the reason, the game's published tag it was reproduced on and that evidence.
No GitHub is reached."""
import importlib.util
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/release"))
spec = importlib.util.spec_from_file_location("release", ROOT / "tools/release/release.py")
release = importlib.util.module_from_spec(spec)
spec.loader.exec_module(release)


class KnownPreexistingTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.run_dir = Path(folder.name) / "run"
        self.proof = Path(folder.name) / "proof"
        self.run_dir.mkdir()
        self.proof.mkdir()

    def check(self, **known):
        entry = {"reason": "the title's own pass", "published": "v0.1.14", "evidence": str(self.proof), **known}
        return {"pass": False, "evidence": str(self.run_dir), "known": entry}

    def test_failure_shown_on_the_published_release_is_accepted(self):
        self.assertEqual(release.known_preexisting(self.check(), "v0.1.14")["published"], "v0.1.14")

    def test_without_known_it_is_refused(self):
        self.assertIsNone(release.known_preexisting({"pass": False, "evidence": str(self.run_dir)}, "v0.1.14"))

    def test_another_tag_than_the_published_is_refused(self):
        self.assertIsNone(release.known_preexisting(self.check(published="v0.1.13"), "v0.1.14"))

    def test_empty_reason_is_refused(self):
        self.assertIsNone(release.known_preexisting(self.check(reason=" "), "v0.1.14"))

    def test_missing_evidence_is_refused(self):
        self.assertIsNone(release.known_preexisting(self.check(evidence=str(self.proof / "nothing")), "v0.1.14"))
        missing_run = dict(self.check(), evidence=str(self.run_dir / "nothing"))
        self.assertIsNone(release.known_preexisting(missing_run, "v0.1.14"))

    def test_a_pass_is_not_a_known_failure(self):
        self.assertIsNone(release.known_preexisting(dict(self.check(), **{"pass": True}), "v0.1.14"))


if __name__ == "__main__":
    unittest.main()
