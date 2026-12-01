"""Ghosts' multiplayer bots and its console line are compiled under GHOSTS_TITLE_MP (runtime/aw_bots.cpp,
runtime/console.cpp). Those conditions stood in regions marked for no game, so Ghosts' own mirror, and the v0.1.0
release built from it, had no bots (the release gate on the AYN Thor, 1 December 2026: an empty opposing team).
This checks that the files as Ghosts' mirror has them (tools/release/release.py: public_text) keep the conditions,
before and after the game moves from tools/release/unreleased.json into GAMES.

    python -B tests/release_ghosts_bots_test.py
"""
import importlib.util
import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/release"))
spec = importlib.util.spec_from_file_location("release", ROOT / "tools/release/release.py")
release = importlib.util.module_from_spec(spec)
spec.loader.exec_module(release)


class GhostsBotsTest(unittest.TestCase):

    def test_ghosts_mirror_keeps_its_bots_and_console_conditions(self):
        path = ROOT / release.UNRELEASED
        titles = json.loads(path.read_text(encoding="utf-8")).get("titles", {}) if path.exists() else {}
        known = frozenset(titles)
        include = frozenset({"ghosts"}) if "ghosts" in known else frozenset()
        for name in ("runtime/aw_bots.cpp", "runtime/console.cpp"):
            with self.subTest(name):
                text = release.public_text((ROOT / name).read_bytes().replace(b"\r\n", b"\n"), include, known)
                self.assertIn(b"defined(GHOSTS_TITLE_MP)", text)
                self.assertIn(b"defined(T_MatchRules_BotDefaults)", text)


if __name__ == "__main__":
    unittest.main()
