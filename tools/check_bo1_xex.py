#!/usr/bin/env python3
"""Reject unsupported Black Ops inputs before generating address-dependent code."""
import argparse
import hashlib
from pathlib import Path

# The campaign and Zombies, CoD.exe (default.xex), of the USA/Europe disc:
# title id 41560855, version 0x00000003 (the disc's own build: base version the
# same), entry 0x824DBDB8, image size 0x2070000. Recompiled with
# config/BO1.toml: 190 jump tables, no boundary errors (docs/BO1-BRINGUP.md).
SUPPORTED_SHA256 = (
    "6027bd4fa4edc750fc60f544ef51feca766290f8a2785e91ebdda6368f281851",
)

# The multiplayer, CoDMP.exe (default_mp.xex), of the same disc: entry
# 0x82536390, image size 0x25F0000. Recompiled with config/BO1MP.toml: 207
# jump tables, no boundary errors. Checked by file name, so neither executable
# passes for the other.
SUPPORTED_SHA256_MP = (
    "b76de77a5b29994579f01d8bfd1f14bc902505dff366ced150851a0c8a7b17f5",
)


def supported(path: Path) -> tuple[str, ...]:
    return SUPPORTED_SHA256_MP if path.name.lower() == "default_mp.xex" else SUPPORTED_SHA256


def verify(path: Path, expected: tuple[str, ...] | None = None) -> None:
    if expected is None:
        expected = supported(path)
    with path.open("rb") as stream:
        prefix = stream.read(128)
        if prefix[:4] != b"XEX2":
            raise ValueError("Black Ops executable does not have an XEX2 header")
        digest = hashlib.sha256(prefix)
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() not in expected:
        raise ValueError("Unsupported Black Ops executable; refusing to use fixed title addresses")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("xex", type=Path, nargs="?", default=Path("bo1/tu0/default.xex"))
    args = parser.parse_args()
    try:
        verify(args.xex)
    except (OSError, ValueError) as error:
        # Do not print input bytes, derived keys or the input's actual digest.
        if isinstance(error, OSError):
            print("Black Ops executable is missing or unreadable")
        else:
            print(error)
        return 1
    print("Supported Black Ops executable verified")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
