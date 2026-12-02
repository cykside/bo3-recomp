"""The READMEs' clips (docs/media/*-cutscene.webp) are whole frames, and tools/readme_clips/webp_full.py writes them so.

A blended animated WebP keeps blocks of an older frame through a fade (flat squares over the sky of Ghosts' clip).
"""
import importlib.util
import io
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LIMIT = 4_500_000

try:
    from PIL import Image
except ImportError:
    Image = None


def animation(data):
    """(canvas width, canvas height, [(x, y, width, height, blended, has alpha) for each frame]) of an animated WebP."""
    assert data[:4] == b"RIFF" and data[8:12] == b"WEBP"
    canvas, frames, pos = None, [], 12
    while pos < len(data):
        name, size = data[pos:pos + 4], struct.unpack("<I", data[pos + 4:pos + 8])[0]
        body = data[pos + 8:pos + 8 + size]
        if name == b"VP8X":
            canvas = (int.from_bytes(body[4:7], "little") + 1, int.from_bytes(body[7:10], "little") + 1)
        elif name == b"ANMF":
            frames.append((int.from_bytes(body[0:3], "little") * 2, int.from_bytes(body[3:6], "little") * 2,
                           int.from_bytes(body[6:9], "little") + 1, int.from_bytes(body[9:12], "little") + 1,
                           not body[15] & 2, body[16:20] == b"ALPH"))
        pos += 8 + size + (size & 1)
    return canvas[0], canvas[1], frames


def whole_frames(data):
    width, height, frames = animation(data)
    return bool(frames) and all(frame == (0, 0, width, height, False, False) for frame in frames[1:]) \
        and frames[0][:4] == (0, 0, width, height) and not frames[0][5]


class ReadmeClipsTest(unittest.TestCase):
    def test_the_clips_are_whole_frames_within_the_size(self):
        clips = sorted((ROOT / "docs/media").glob("*-cutscene.webp"))
        self.assertTrue(clips)
        for clip in clips:
            with self.subTest(clip=clip.name):
                data = clip.read_bytes()
                self.assertTrue(whole_frames(data), "a frame leaves part of the picture to the frame before")
                self.assertLessEqual(len(data), LIMIT)

    @unittest.skipIf(Image is None, "Pillow is not installed")
    def test_a_slow_fade_is_drawn_whole(self):
        spec = importlib.util.spec_from_file_location("webp_full", ROOT / "tools/readme_clips/webp_full.py")
        webp_full = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(webp_full)
        # The left of the picture brightens 4 levels a frame, under what a blending encoder lets pass (Pillow's own
        # animation is up to 20 levels behind there); noise on the right keeps every frame a frame of its own.
        levels = [40 + 4 * i for i in range(25)]
        frames = [Image.new("RGB", (64, 64), (level, level, level)) for level in levels]
        for i, frame in enumerate(frames):
            frame.paste(Image.effect_noise((16, 64), 60 + i).convert("RGB"), (48, 0))
        data, quality = webp_full.fit(frames, 8, 40, LIMIT)
        self.assertEqual(quality, 40)
        self.assertTrue(whole_frames(data))
        shown = Image.open(io.BytesIO(data))
        self.assertEqual(shown.n_frames, len(levels))
        for i, level in enumerate(levels):
            shown.seek(i)
            low, high = shown.convert("L").crop((0, 0, 40, 64)).getextrema()
            self.assertLessEqual(max(abs(low - level), abs(high - level)), 3, f"frame {i}")

    @unittest.skipIf(Image is None, "Pillow is not installed")
    def test_the_quality_is_lowered_to_the_size(self):
        spec = importlib.util.spec_from_file_location("webp_full", ROOT / "tools/readme_clips/webp_full.py")
        webp_full = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(webp_full)
        frames = [Image.effect_noise((64, 64), 60 + i).convert("RGB") for i in range(4)]
        whole = len(webp_full.encode(frames, 8, 40))
        limit = len(webp_full.encode(frames, 8, 20))
        self.assertLess(limit, whole)
        data, quality = webp_full.fit(frames, 8, 40, limit)
        self.assertLessEqual(len(data), limit)
        self.assertEqual(quality, 20)
        with self.assertRaises(SystemExit):
            webp_full.fit(frames, 8, 40, 100)


if __name__ == "__main__":
    unittest.main()
