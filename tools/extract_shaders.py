#!/usr/bin/env python3
"""Pull every compiled shader out of the game's fastfiles, as raw microcode.

A fastfile is an 'IWffu100' or 'IWff0100' header, a table of pictures, and one
zlib stream (in blocks behind 'IWffs100' when the file is signed). Inside,
a compiled shader is in two parts:

  - the D3D shader object, which holds Microsoft's shader header, tagged
    0x102A1100 for a pixel shader and 0x102A1101 for a vertex shader: the
    constant table, the debug record and the shader's name;
  - the program the GPU is given, `header[+0x08]` bytes long.

The microcode is a part of the program, not the whole of it: the header's
seventh word is the offset of a table whose first two words say where in the
program the microcode starts and how many bytes it is (the rule
runtime/shader_preload.cpp and launcher/zone/shaders.cpp read a shader by).

Where the program lies depends on the title's load order. Modern Warfare 2
streams it before its object, ending where the object starts (40 bytes before
a pixel shader's header, 872 before a vertex shader's, whose fetch tables come
first); other titles put it elsewhere near the header. So the place is
searched for, nearest first on both sides, and a window is taken only when the
table's bytes there are a whole program: control flow that ends, allocates, and
runs every instruction that follows it. That last condition is what makes the
search safe. A window that merely decodes proves nothing -- every 4-bit
control flow opcode is defined, and zeroes decode as `nop`s -- and an earlier
version of this tool, which took the first window of `header[+0x08]` bytes
after the header that decoded, wrote out blobs that ran a tenth of their own
length: 48,340 of the 48,736 it found in Modern Warfare 2's fastfiles.

Black Ops' fastfiles are encrypted and Modern Warfare 3's stream is not zlib
at the place this looks; for those, MW2_DUMP_SHADERS writes what a run draws
with.

Usage: extract_shaders.py <outdir> [fastfile ...]     (default: mw2/game/*.ff)
"""
import zlib, struct, sys, os, glob, hashlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from xenos_shader import decode_control_flow, plausible, EXEC_OPCODES

MAGIC = {0x102A1100: "pixel", 0x102A1101: "vertex"}
TAG_PREFIX = b"\x10\x2a\x11"

MAX_CONTAINER = 0x20000
SEARCH_LIMIT = 0x1000   # how far from a header its program may start or end
# From the start of the D3D object to the header in it: Modern Warfare 2's.
PRELUDE = {"pixel": 40, "vertex": 872}


def zone(path):
    """The fastfile's zone, decompressed; empty if this cannot read it."""
    data = open(path, "rb").read()
    if data[:8] not in (b"IWffu100", b"IWff0100"):
        return b""
    streams = []
    pictures = struct.unpack_from(">I", data, 0x19)[0]
    body = 0x1D + pictures * 12 + 8
    if body < len(data):
        if data[body:body + 8] == b"IWffs100":
            # Signed: 2 MB of stream after every 8 KB of hashes.
            stream, at = bytearray(), body + 0x2000
            while at < len(data):
                at += 0x2000
                if at >= len(data):
                    break
                stream += data[at:at + 0x200000]
                at += 0x200000
            streams.append(bytes(stream))
        else:
            streams.append(data[body:])
    streams.append(data[12:])                   # the older titles: no picture table
    start = data.find(b"\x78\xda")
    if start >= 0:
        streams.append(data[start:])
    for stream in streams:
        try:
            out = zlib.decompressobj().decompress(stream)
            if len(out) > 1024:
                return out
        except zlib.error:
            pass
    print(f"  {os.path.basename(path)}: no zlib stream found", file=sys.stderr)
    return b""


def whole_program(code):
    """True if `code` is one program from its first dword to its last.

    The control flow has to end and allocate, and the instructions it runs,
    with the control flow itself, have to be all of the dwords (the compiler
    pads with at most one instruction).
    """
    if len(code) < 12 or len(code) % 4:
        return False
    words = list(struct.unpack_from(f">{len(code)//4}I", code, 0))
    flow, terminated = decode_control_flow(words)
    if not plausible(flow, terminated):
        return False
    ran = sum(cf.count for cf in flow if cf.opcode in EXEC_OPCODES)
    used = (ran + (len(flow) + 1) // 2) * 3
    return ran > 0 and len(words) - 3 <= used <= len(words)


def containers(raw):
    """Every plausible shader header in a zone, in order."""
    found, off = [], 0
    while True:
        i = raw.find(TAG_PREFIX, off)
        if i < 0:
            return found
        off = i + 1
        if i + 28 > len(raw):
            continue
        tag, size, program = struct.unpack_from(">3I", raw, i)
        if tag not in MAGIC or not (32 <= size <= MAX_CONTAINER) or i + size > len(raw):
            continue
        if not (12 <= program <= MAX_CONTAINER) or program % 4:
            continue
        found.append((i, tag, size, program))


def microcode_for(raw, spots, k):
    """The microcode of the k-th header of `spots`, or None."""
    i, tag, size, length = spots[k]
    table = struct.unpack_from(">I", raw, i + 24)[0]
    if table + 8 > size:
        return None
    offset, count = struct.unpack_from(">2I", raw, i + table)
    if not count or count % 4 or offset > 4096 or offset + count > length:
        return None
    low = spots[k - 1][0] if k else 0
    high = spots[k + 1][0] if k + 1 < len(spots) else len(raw)
    exact = i - PRELUDE[MAGIC[tag]] - length
    before = range(i - length, max(low, i - length - SEARCH_LIMIT, 0) - 1, -1)
    after = range(i + size, min(high, i + size + SEARCH_LIMIT, len(raw) - length))
    for start in ([exact] if exact >= 0 else []) + list(before) + list(after):
        code = raw[start + offset:start + offset + count]
        if whole_program(code):
            return code
    return None


def main():
    outdir = sys.argv[1] if len(sys.argv) > 1 else "out/shaders"
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    files = sys.argv[2:] or sorted(glob.glob(os.path.join(root, "mw2/game/*.ff")))
    os.makedirs(outdir, exist_ok=True)

    seen, counts, scanned, recovered = set(), {"vertex": 0, "pixel": 0}, 0, 0
    for path in files:
        raw = zone(path)
        if not raw:
            continue
        spots = containers(raw)
        hits = 0
        for k, (i, tag, size, length) in enumerate(spots):
            code = microcode_for(raw, spots, k)
            if code is None:
                continue
            hits += 1
            digest = hashlib.sha1(code).hexdigest()[:16]
            if digest in seen:
                continue
            seen.add(digest)
            counts[MAGIC[tag]] += 1
            open(os.path.join(outdir, f"{MAGIC[tag]}_{digest}.ucode"), "wb").write(code)
        scanned += len(spots)
        recovered += hits
        print(f"{os.path.basename(path):28} {len(raw)//1024:7} KB zone, "
              f"{len(spots):5} headers, {hits:5} programs", flush=True)

    print(f"\n{recovered} of {scanned} headers yielded a program "
          f"({100 * recovered // max(scanned, 1)}%)")
    print(f"{len(seen)} distinct -> {outdir}  "
          f"({counts['vertex']} vertex, {counts['pixel']} pixel)")


if __name__ == "__main__":
    main()
