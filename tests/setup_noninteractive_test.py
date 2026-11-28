"""setup\\setup.ps1 with nobody at the keyboard (a scheduled task, another program's pipe, PowerShell started
-NonInteractive) and without -Yes: its questions take their defaults instead of ending the run in "You cannot
call a method on a null-valued expression", and answers that are piped in are still read.

Each run is stopped by one of the script's own checks before it writes or downloads anything: a disc image that
is not there (-PushIso always wants one), or -Instance with a part of the game it is not for. Windows only."""
import shutil
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
POWERSHELL = shutil.which("powershell")
NO_ISO = "Give the disc image with -Iso <path>."
NOT_MP = "-Instance is for -Title mp"


def setup(*arguments, typed=None, flags=()):
    """The script's output with `typed` as all there is to read (None: nothing at all)."""
    run = subprocess.run(
        [POWERSHELL, "-NoProfile", "-ExecutionPolicy", "Bypass", *flags, "-File", str(ROOT / "setup/setup.ps1"),
         "-Iso", str(ROOT / "no-such-image.iso"), "-PushIso", *arguments],
        input=typed, stdin=subprocess.DEVNULL if typed is None else None,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=120)
    return run.returncode, run.stdout


@unittest.skipUnless(POWERSHELL, "Windows PowerShell is not here")
class NoKeyboardTest(unittest.TestCase):
    def assert_stopped_by(self, check, code, output):
        self.assertNotIn("null-valued", output)
        self.assertIn(check, output)
        self.assertNotEqual(code, 0)

    def test_closed_input_takes_the_defaults(self):
        code, output = setup()
        self.assert_stopped_by(NO_ISO, code, output)
        self.assertEqual(output.count("no keyboard to answer with"), 1, output)

    def test_the_default_taken_is_the_documented_one(self):
        # Both titles is the default, which -Instance refuses: the question was answered with it.
        self.assert_stopped_by(NOT_MP, *setup("-Instance", "2"))

    def test_powershell_started_noninteractive(self):
        self.assert_stopped_by(NO_ISO, *setup(flags=("-NonInteractive",)))

    def test_piped_answers_are_still_read(self):
        # "mp" and "pc" answer the two questions, so -Instance is content; the image's path is then asked for
        # and the input has run out.
        code, output = setup("-Instance", "2", typed="mp\npc\n")
        self.assertNotIn(NOT_MP, output)
        self.assert_stopped_by(NO_ISO, code, output)

    def test_yes_asks_nothing(self):
        code, output = setup("-Yes")
        self.assert_stopped_by(NO_ISO, code, output)
        self.assertNotIn("no keyboard to answer with", output)


if __name__ == "__main__":
    unittest.main()
