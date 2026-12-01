#!/usr/bin/env python3
"""Decrypt + decompress (basic, or none) an XEX2 into its raw PE image, and dump PE sections.

The key every retail XEX's session key is encrypted with is not kept in this file. It is taken, in order, from
  XEX_RETAIL_KEY       32 hex digits in the environment;
  XEX_RETAIL_KEY_FILE  a file holding them;
  the recompiler's source, XenonRecomp/XenonUtils/xex.h beside this folder (or under XENON_RECOMP), which
                       build.sh and setup/ clone before they run this, and which has it for its own use.
"""
import struct, sys, subprocess, os, shutil, re

OPENSSL = shutil.which("openssl") or (r"C:\Program Files\Git\usr\bin\openssl.exe" if os.path.exists(r"C:\Program Files\Git\usr\bin\openssl.exe") else "openssl")
ZERO_IV = "00"*16

def _key_of(text):
    digits = re.sub(r"0[xX]|[\s,:]", "", text)
    return digits.upper() if re.fullmatch(r"[0-9a-fA-F]{32}", digits) else None

def retail_key():
    """The retail key as 32 hex digits; exits with what to do when it is nowhere. Never printed."""
    tried = []
    value = os.environ.get("XEX_RETAIL_KEY")
    if value:
        key = _key_of(value)
        if key: return key
        tried.append("XEX_RETAIL_KEY is set but is not 32 hex digits")
    path = os.environ.get("XEX_RETAIL_KEY_FILE")
    if path:
        try:
            key = _key_of(open(path, encoding="utf-8", errors="replace").read())
        except OSError as error:
            key = None
            tried.append(f"XEX_RETAIL_KEY_FILE ({path}) cannot be read: {error.strerror}")
        else:
            if not key: tried.append(f"XEX_RETAIL_KEY_FILE ({path}) does not hold 32 hex digits")
        if key: return key
    here = os.path.dirname(os.path.abspath(__file__))
    roots = [os.environ.get("XENON_RECOMP"), os.path.join(here, "..", "XenonRecomp"), "XenonRecomp"]
    for root in [r for r in roots if r]:
        header = os.path.join(root, "XenonUtils", "xex.h")
        try:
            text = open(header, encoding="utf-8", errors="replace").read()
        except OSError:
            tried.append(f"{os.path.normpath(header)} is not there")
            continue
        found = re.search(r"Xex2RetailKey\s*\[[^\]]*\]\s*=\s*\{([^}]*)\}", text)
        key = _key_of(found.group(1)) if found else None
        if key: return key
        tried.append(f"{os.path.normpath(header)} has no Xex2RetailKey of 16 bytes")
    sys.exit("xexdump: this XEX is encrypted with the console's retail key, which this tool does not carry.\n"
             "  Give it in XEX_RETAIL_KEY (32 hex digits) or XEX_RETAIL_KEY_FILE (a file holding them), or clone\n"
             "  the recompiler first (./build.sh or setup/ does: XenonRecomp/XenonUtils/xex.h has it).\n"
             + "".join(f"  tried: {line}\n" for line in tried))

def aes_cbc_dec(key_hex, data):
    return subprocess.run(
        [OPENSSL,"enc","-aes-128-cbc","-d","-K",key_hex,"-iv",ZERO_IV,"-nopad"],
        input=data, capture_output=True, check=True).stdout

def load(path):
    d = open(path,"rb").read()
    u32 = lambda o: struct.unpack_from(">I",d,o)[0]
    u16 = lambda o: struct.unpack_from(">H",d,o)[0]
    assert d[:4]==b"XEX2"
    header_size = u32(8); sec_off = u32(0x10); nopt = u32(0x14)
    hdrs = {}
    for i in range(nopt):
        k,v = struct.unpack_from(">II",d,0x18+i*8); hdrs[k]=v
    enc_key = d[sec_off+336:sec_off+352]
    ff = hdrs[0x000003FF]
    ffsize=u32(ff); enc=u16(ff+4); comp=u16(ff+6)
    src = d[header_size:]
    if enc == 1:
        session = aes_cbc_dec(retail_key(), enc_key)
        # pad src to 16-byte multiple for openssl
        pad = (-len(src)) % 16
        src = aes_cbc_dec(session.hex(), src + bytes(pad))[:len(src)+pad]
    if comp == 0:       # stored as it is: what applying a title update writes
        return bytes(src), hdrs, d
    assert comp == 1, f"unsupported compression {comp}"
    n = (ffsize - 8)//8
    out = bytearray(); p = 0
    for i in range(n):
        ds, zs = struct.unpack_from(">II", d, ff+8+i*8)
        out += src[p:p+ds]; p += ds
        out += bytes(zs)
    return bytes(out), hdrs, d

if __name__ == "__main__":
    img, hdrs, raw = load(sys.argv[1])
    out = sys.argv[2]
    open(out,"wb").write(img)
    print(f"# image {len(img)} bytes -> {out}", file=sys.stderr)
    assert img[:2]==b"MZ", f"not a PE after decrypt: {img[:8].hex()}"
    e_lfanew = struct.unpack_from("<I", img, 0x3C)[0]
    assert img[e_lfanew:e_lfanew+4]==b"PE\0\0"
    fh = e_lfanew+4
    machine, nsec, ts, psym, nsym, opt_sz, chars = struct.unpack_from("<HHIIIHH", img, fh)
    oh = fh+20
    base = struct.unpack_from("<I", img, oh+28)[0]
    ep   = struct.unpack_from("<I", img, oh+16)[0]
    print(f"machine=0x{machine:04X} sections={nsec} image_base=0x{base:08X} entry_rva=0x{ep:08X} -> 0x{base+ep:08X}")
    sh = oh+opt_sz
    for i in range(nsec):
        p = sh+i*40
        nm = img[p:p+8].rstrip(b"\0").decode('latin-1')
        vsz, va, rsz, ra = struct.unpack_from("<IIII", img, p+8)
        ch, = struct.unpack_from("<I", img, p+36)
        print(f"  {nm:<9} va=0x{base+va:08X} vsize=0x{vsz:08X} rawoff=0x{ra:08X} rawsize=0x{rsz:08X} chars=0x{ch:08X}")
