"""A README clip's animated WebP against its MP4 or its recording, frame by frame (encode.sh runs it).

check_clip.py <clip.webp> <clip.mp4> [--ffmpeg PATH] [--limit N] [--slack S]
check_clip.py <clip.webp> <raw.mp4> --source START LENGTH FPS [--vf FILTERS] [--ffmpeg PATH] [--limit N]

Each WebP frame, as a viewer composes it, is compared by 8x8 block (the block's mean absolute
difference, 0-255) with the video's frames at the WebP's size, and a block counts as its nearest
among the video's frames within --slack seconds of the WebP frame's moment. Prints the worst
block of the worst frame, the median over frames of each frame's worst block, and the largest
share of a frame's blocks above 24. Exits 1 when the worst block is above --limit (32).

Against the MP4 (60 fps, slack 0.07 s) the two files pick their frames from a 120 Hz recording
separately, so in fast motion (and in the app's FPS line) no MP4 frame is the WebP's: the worst
block there is 84-205 for a correct clip and tells little; the median shows a clip-wide fault.
With --source the video is the recording cut and filtered as encode.sh fed the encoder, at the
WebP's rate with no slack, so each WebP frame is compared with the very picture it was made
from: what remains is the encoder's own loss (14-27 in the clips of 1 Dec 2026, quality 15-40),
and a block left from an older frame shows at once (36-239 in the blended clips they replaced).
"""
import argparse
import collections
import subprocess
import sys

import numpy as np
from PIL import Image

MP4_FPS = 60
MP4_SLACK = 0.07


def webp_frames(path):
    im = Image.open(path)
    for i in range(im.n_frames):
        im.seek(i)
        im.load()  # a frame's duration is known once it is decoded
        yield im.info["duration"], np.asarray(im.convert("RGB"), dtype=np.int16)


def measure(webp, video, ffmpeg="ffmpeg", slack=MP4_SLACK, rate=MP4_FPS, cut=(), vf=""):
    """(worst block, median of the frames' worst blocks, largest share of blocks above 24, frames compared).

    `cut` is ffmpeg input options for the video (["-ss", start, "-t", length]), `vf` filters before the
    rate and the scaling."""
    worst, share, moment = [], [], 0.0
    near, last, pipe, size = collections.deque(), -1, None, 0
    for duration, frame in webp_frames(webp):
        height, width = frame.shape[:2]
        if pipe is None:
            size = width * height * 3
            pipe = subprocess.Popen([ffmpeg, "-v", "error", *cut, "-i", video, "-an", "-vf",
                                     f"{vf + ',' if vf else ''}fps={rate},scale={width}:{height}:flags=lanczos",
                                     "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], stdout=subprocess.PIPE)
        first, final = round((moment - slack) * rate), round((moment + slack) * rate)
        while last < final and len(chunk := pipe.stdout.read(size)) == size:
            last += 1
            near.append((last, np.frombuffer(chunk, np.uint8).reshape(height, width, 3)))
        while near and near[0][0] < first:
            near.popleft()
        moment += duration / 1000
        if not near:
            break  # the video ended a frame before the WebP
        blocks = np.min([np.abs(frame - want).mean(axis=2)[:height // 8 * 8, :width // 8 * 8]
                         .reshape(height // 8, 8, width // 8, 8).mean(axis=(1, 3)) for _, want in near], axis=0)
        worst.append(blocks.max())
        share.append((blocks > 24).mean())
    pipe.kill()
    return max(worst), float(np.median(worst)), max(share), len(worst)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("webp")
    ap.add_argument("video", help="the clip's MP4, or with --source the recording")
    ap.add_argument("--ffmpeg", default="ffmpeg")
    ap.add_argument("--limit", type=float, default=32)
    ap.add_argument("--slack", type=float, help=f"seconds; {MP4_SLACK} against the MP4, 0 with --source")
    ap.add_argument("--source", nargs=3, metavar=("START", "LENGTH", "FPS"), help="the cut and rate encode.sh gave the WebP")
    ap.add_argument("--vf", default="", help="with --source: encode.sh's VF")
    args = ap.parse_args()
    if args.source:
        start, length, fps = args.source
        options = dict(slack=args.slack or 0, rate=float(fps), cut=["-ss", start, "-t", length], vf=args.vf)
    else:
        options = dict(slack=MP4_SLACK if args.slack is None else args.slack)
    worst, median, share, count = measure(args.webp, args.video, args.ffmpeg, **options)
    print(f"{args.webp}: {count} frames, worst 8x8 block {worst:.1f}, median of the frames' worst {median:.1f}, "
          f"largest share of blocks above 24: {share * 100:.2f}%")
    sys.exit(1 if worst > args.limit else 0)


if __name__ == "__main__":
    main()
