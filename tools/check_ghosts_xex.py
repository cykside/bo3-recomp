#!/usr/bin/env python3
"""Reject unsupported Ghosts inputs before generating address-dependent code."""
import argparse
import hashlib
from pathlib import Path

# The campaign, default.pe (default.xex), of the USA/Europe game disc: title id
# 415608FC, version 0x00000005 (the disc's own build: base version the same),
# media id 3CC5A411, entry 0x825B6D48, image size 0x24E0000. Recompiled with
# config/GHOSTS.toml (docs/GHOSTS-BRINGUP.md). The install disc's default.xex
# is the same file.
SUPPORTED_SHA256 = (
    "3e6f27984e295394abb16d9e24662c73162ccc98c09161e5fcfa39a2c9c363f0",
)

# The multiplayer and Extinction, default_mp.pe (default_mp.xex), of the same
# disc: entry 0x826CF8A8, image size 0x24B0000. Recompiled with
# config/GHOSTSMP.toml. Checked by file name, so neither executable passes for
# the other.
SUPPORTED_SHA256_MP = (
    "342ac383bdcee178666c5f1cab39e32b51744bf2e8d06c5a6741da45164b8c1c",
)


def supported(path: Path) -> tuple[str, ...]:
    return SUPPORTED_SHA256_MP if path.name.lower() == "default_mp.xex" else SUPPORTED_SHA256


def verify(path: Path, expected: tuple[str, ...] | None = None) -> None:
    if expected is None:
        expected = supported(path)
    with path.open("rb") as stream:
        prefix = stream.read(128)
        if prefix[:4] != b"XEX2":
            raise ValueError("Ghosts executable does not have an XEX2 header")
        digest = hashlib.sha256(prefix)
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() not in expected:
        raise ValueError("Unsupported Ghosts executable; refusing to use fixed title addresses")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("xex", type=Path, nargs="?", default=Path("ghosts/tu0/default.xex"))
    args = parser.parse_args()
    try:
        verify(args.xex)
    except (OSError, ValueError) as error:
        # Do not print input bytes, derived keys or the input's actual digest.
        if isinstance(error, OSError):
            print("Ghosts executable is missing or unreadable")
        else:
            print(error)
        return 1
    print("Supported Ghosts executable verified")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
