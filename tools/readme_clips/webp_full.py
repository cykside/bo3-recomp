"""Animated WebP of whole frames, for the README clips (called by encode.sh).

webp_full.py <out.webp> <width> <height> <fps> <quality> <max MB>   (rgb24 frames on stdin)

Every frame is a key frame: the whole picture, drawn over the last one without blending.
An encoder left to blend (ffmpeg's libwebp_anim, which has no switch for it) leaves an 8x8
block out of a frame when it is within a tolerance of the frame before (12 levels at quality
40), so through a fade or any slow change a block is never drawn again and stays as it was:
flat squares of an old frame over the sky of Ghosts' clip and in all eight clips of December
2026. Whole frames cost more bytes, so the quality is the highest one, not above the one
asked for, that keeps the file within <max MB> (10^6 bytes).
"""
import io
import sys

from PIL import Image


def encode(frames, fps, quality):
    out = io.BytesIO()
    frames[0].save(out, "WEBP", save_all=True, append_images=frames[1:], duration=round(1000 / fps), loop=0,
                   quality=quality, method=4, kmax=1, allow_mixed=False)
    return out.getvalue()


def fit(frames, fps, quality, limit):
    """The file at the highest quality from 1 to `quality` that is no larger than `limit` bytes, and that quality."""
    data = encode(frames, fps, quality)
    if len(data) <= limit:
        return data, quality
    low, high, best = 1, quality - 1, None
    while low <= high:
        mid = (low + high) // 2
        data = encode(frames, fps, mid)
        if len(data) <= limit:
            best, low = (data, mid), mid + 1
        else:
            high = mid - 1
    if best is None:
        raise SystemExit(f"webp_full: over {limit} bytes even at quality 1; fewer frames or a smaller picture")
    return best


def main():
    path, width, height, fps, quality, max_mb = sys.argv[1:]
    width, height, size = int(width), int(height), int(width) * int(height) * 3
    frames = []
    while len(chunk := sys.stdin.buffer.read(size)) == size:
        frames.append(Image.frombytes("RGB", (width, height), chunk))
    if not frames:
        raise SystemExit("webp_full: no frames on stdin")
    data, used = fit(frames, float(fps), int(quality), int(float(max_mb) * 1e6))
    with open(path, "wb") as f:
        f.write(data)
    print(f"{path}: {len(frames)} whole frames, quality {used}, {len(data)} bytes")


if __name__ == "__main__":
    main()
