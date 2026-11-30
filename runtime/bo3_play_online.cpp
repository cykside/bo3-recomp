// Black Ops III's Play Online on this project's stand-in for the publisher's
// servers (online/demonware.cpp).
//
// The title takes its playlists (and the message of the day and the featured
// cards) only with the publisher's signature on them: the file is one line
// of six characters and an ECDSA signature in base64, then the text, and
// sub_8256B550 checks the signature over the text's Tiger hash against a key
// in the executable before it hands the text to the playlists' parser
// (sub_826A4D70). Nobody but the publisher can sign for that key, so the
// stand-in's playlists (relay/playlists_bo3.info) cannot carry a signature
// the title would take.
//
// While the stand-in is what the title is logged on to, the check is
// answered here: the text starts after the first line, whatever that line
// is. Every byte of such a file was written in this process (the lobby is
// not a socket), so there is no stranger's file for the check to keep out.
// Signed out, or with no stand-in, the title's own check runs.
#include <ppc_recomp_shared.h>
#include "title.h"
#include "online/demonware.h"

#include <cstdint>
#include <cstring>

#if defined(T_Live_VerifySignedFile)

GUEST_HOOK(T_Live_VerifySignedFile)
{
    if (!online::demonware::Served()) { GUEST_ORIG(T_Live_VerifySignedFile)(ctx, base); return; }
    const uint32_t text = ctx.r4.u32, size = ctx.r5.u32;
    const auto* start = text ? reinterpret_cast<const char*>(base + text) : nullptr;
    const auto* line = start ? static_cast<const char*>(std::memchr(start, '\n', size)) : nullptr;
    ctx.r3.u64 = line ? text + uint32_t(line + 1 - start) : 0;
}

#endif
