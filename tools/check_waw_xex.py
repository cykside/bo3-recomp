#!/usr/bin/env python3
"""Reject unsupported World at War inputs before generating address-dependent code."""
import argparse
import hashlib
from pathlib import Path

# The campaign and Nazi Zombies, CoD.exe (default.xex), of the USA/Europe disc:
# title id 4156081C, version 0x00000008 (the disc's own build: base version the
# same), entry 0x82384158, image size 0x2F30000. Recompiled with
# config/WAW.toml: 265 jump tables, no boundary errors (docs/WAW-BRINGUP.md).
SUPPORTED_SHA256 = (
    "a2ab3112c97c6e41203e557cef8f30fe4e58aeee3dc77e6804a7426013a53954",
)

# The multiplayer, CoDMP.exe (default_mp.xex), of the same disc: entry
# 0x8238F5B0, image size 0x40B0000. Recompiled with config/WAWMP.toml: 244
# jump tables, no boundary errors. Checked by file name, so neither executable
# passes for the other.
SUPPORTED_SHA256_MP = (
    "d0559721e86aabb9ca38720504719d36b4873827960a7efb0e87cc562d6abce9",
)


def supported(path: Path) -> tuple[str, ...]:
    return SUPPORTED_SHA256_MP if path.name.lower() == "default_mp.xex" else SUPPORTED_SHA256


def verify(path: Path, expected: tuple[str, ...] | None = None) -> None:
    if expected is None:
        expected = supported(path)
    with path.open("rb") as stream:
        prefix = stream.read(128)
        if prefix[:4] != b"XEX2":
            raise ValueError("World at War executable does not have an XEX2 header")
        digest = hashlib.sha256(prefix)
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() not in expected:
        raise ValueError("Unsupported World at War executable; refusing to use fixed title addresses")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("xex", type=Path, nargs="?", default=Path("waw/tu0/default.xex"))
    args = parser.parse_args()
    try:
        verify(args.xex)
    except (OSError, ValueError) as error:
        # Do not print input bytes, derived keys or the input's actual digest.
        if isinstance(error, OSError):
            print("World at War executable is missing or unreadable")
        else:
            print(error)
        return 1
    print("Supported World at War executable verified")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
