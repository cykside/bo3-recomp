// Nt*VirtualMemory / Mm* -- guest memory management over the heaps in kernel.cpp.
#include <ppc_recomp_shared.h>
#include "kernel.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>
#include "../diagnostics.h"
#include "../guest_memory.h"
#include "../guest.h"
#include "../log.h"

namespace
{
    constexpr uint32_t X_MEM_COMMIT  = 0x00001000;
    constexpr uint32_t X_MEM_RESERVE = 0x00002000;
    constexpr uint32_t X_MEM_RELEASE = 0x00008000;

    // MW2_RESERVE_GUARD=1: does the title write past the end of what it
    // reserved? Every reservation gets 64 KB behind it filled with a pattern,
    // and the pattern is read again twice a second and at every later call:
    // the first bytes changed are logged with the reservation, who made it
    // (the link register) and how far past its end the writes reach. So is a
    // commit that runs past its reservation's end. The title's layout differs
    // from a run without the switch by those 64 KB each, which is the point:
    // what would have landed in the next allocation lands in the pattern.
    constexpr uint32_t kGuardBytes = 0x10000;
    constexpr uint8_t kGuardPattern = 0xC5;
    struct Reservation { uint32_t address, size, caller; bool reported; };
    std::mutex g_guardLock;
    std::vector<Reservation> g_reservations;

    bool Guarding()
    {
        static const bool on = diag::Flag("MW2_RESERVE_GUARD");
        return on;
    }

    void CheckGuards()
    {
        std::lock_guard lock(g_guardLock);
        for (Reservation& r : g_reservations)
        {
            if (r.reported) continue;
            const uint8_t* guard = GuestPtr<uint8_t>(r.address + r.size);
            uint32_t first = kGuardBytes, last = 0, changed = 0;
            for (uint32_t i = 0; i < kGuardBytes; i++)
                if (guard[i] != kGuardPattern) { if (first == kGuardBytes) first = i; last = i; changed++; }
            if (!changed) continue;
            r.reported = true;
            LOGE("reserve-guard: %u bytes written past the end of the reservation %08X + %u (reserved from %08X): "
                 "from %u to %u bytes past it, the first eight %02X %02X %02X %02X %02X %02X %02X %02X",
                 changed, r.address, r.size, r.caller, first, last,
                 guard[first], guard[first + 1], guard[first + 2], guard[first + 3],
                 guard[first + 4], guard[first + 5], guard[first + 6], guard[first + 7]);
        }
    }

    void GuardReservation(uint32_t address, uint32_t size, uint32_t type, uint32_t caller)
    {
        std::memset(GuestPtr<uint8_t>(address + size), kGuardPattern, kGuardBytes);
        LOGW("reserve-guard: reservation %08X + %u (type %08X) from %08X%s", address, size, type, caller,
             (address + size) & 0xFFFF ? ", its end not on 64 KB" : "");
        {
            std::lock_guard lock(g_guardLock);
            g_reservations.push_back({ address, size, caller, false });
        }
        static std::once_flag started;
        std::call_once(started, [] {
            std::thread([] { for (;;) { std::this_thread::sleep_for(std::chrono::milliseconds(500)); CheckGuards(); } }).detach();
        });
    }

    // A commit that reaches past the end of the reservation it starts in.
    void GuardCommit(uint32_t address, uint32_t size, uint32_t caller)
    {
        std::lock_guard lock(g_guardLock);
        for (const Reservation& r : g_reservations)
            if (address >= r.address && address <= r.address + r.size && address + size > r.address + r.size)
                LOGE("reserve-guard: commit %08X + %u from %08X runs %u bytes past the end of the reservation %08X + %u",
                     address, size, caller, address + size - (r.address + r.size), r.address, r.size);
    }

    void GuardRelease(uint32_t address)
    {
        std::lock_guard lock(g_guardLock);
        std::erase_if(g_reservations, [address](const Reservation& r) { return r.address == address; });
    }
}

PPC_FUNC(__imp__NtAllocateVirtualMemory)
{
    auto* basePtr = GuestPtr<be32>(ctx.r3.u32);
    auto* sizePtr = GuestPtr<be32>(ctx.r4.u32);
    uint32_t type = ctx.r5.u32;

    if (!basePtr || !sizePtr) { ctx.r3.u64 = X_STATUS_INVALID_PARAMETER; return; }

    uint32_t requested = *sizePtr;
    uint32_t wanted    = *basePtr;
    uint32_t size = (requested + 0xFFF) & ~0xFFFu;
    if (!size) { ctx.r3.u64 = X_STATUS_INVALID_PARAMETER; return; }

    // A commit onto an existing reservation just succeeds in place.
    if (wanted && (type & X_MEM_COMMIT) && !(type & X_MEM_RESERVE))
    {
        if (Guarding()) { CheckGuards(); GuardCommit(wanted, size, uint32_t(ctx.lr)); }
        *sizePtr = size;
        ctx.r3.u64 = X_STATUS_SUCCESS;
        return;
    }

    // The console makes a reservation that asks for large pages (0x20000000,
    // which every one of Black Ops III's does) at a multiple of 64 KB, and
    // Black Ops III counts on it: the console library's heap (in the zombies
    // sub_826DEAB8, made by sub_826DEE20 with a 704 KB reservation from
    // 826DF16C; from 826EC7B4 in the multiplayer) counts its blocks from 64 KB
    // boundaries, and with the reservation at a multiple of 4 KB only it
    // wrote two bytes 2 and 3 past the reservation's end -- in Shadows of
    // Evil the lowest bytes of the "Stream" thread's stack block, which that
    // thread reaches only with its stack full (MW2_RESERVE_GUARD; with the
    // page behind the reservation read-only the first write faulted at its
    // end + 2). It does so in Shadows of Evil, The Giant and a match on
    // Combine; at 64 KB the guard sees nothing written past any reservation
    // in any of them (docs/BO3-BRINGUP.md).
    // And Black Ops counts on it: with its 8 MB "TL_MemAlloc support" heap at
    // a multiple of 4 KB only, the first word of the heap's header (the kind
    // of heap, 0) was 3 half a second into the start, every later allocation
    // from it came back empty
    // and the job queue span in its allocation the first time its list of
    // free nodes ran out, minutes into a level (docs/BO1-BRINGUP.md). What
    // wrote there, by a write watch on the word: the console library's own
    // heap (sub_824D2E68 and sub_824D2530, under the title's allocator
    // sub_8239D790), whose 512 KB reservation at 86224000 ended at 862A4000,
    // where the job heap's began: it writes its blocks' headers past the end
    // of a reservation that does not end on 64 KB.
    // So this is the kernel's answer made the console's, not a way round the
    // title. The other titles keep the 4 KB they were tested with.
#if defined(BO3_TITLE) || defined(BO1_TITLE)
    constexpr uint32_t kGranularity = 0x10000;
#else
    constexpr uint32_t kGranularity = 0x1000;
#endif
    // MW2_RESERVE_GUARD=4096 guards and reserves at 4 KB whatever the title.
    const bool guarded = Guarding();
    const uint32_t granularity = guarded && diag::Number("MW2_RESERVE_GUARD") == 0x1000 ? 0x1000 : kGranularity;
#if defined(BO1_TITLE)
    // Below 0x80000000, as the console's is (guest_memory.h).
    uint32_t addr = kernel::AllocateVirtual(guarded ? size + kGuardBytes : size, granularity);
#else
    uint32_t addr = kernel::AllocateGuest(guarded ? size + kGuardBytes : size, granularity);
#endif
    if (!addr) { LOGW("NtAllocateVirtualMemory: out of guest heap (%u bytes)", size); ctx.r3.u64 = X_STATUS_NO_MEMORY; return; }
    if (guarded) { CheckGuards(); GuardReservation(addr, size, type, uint32_t(ctx.lr)); }

    *basePtr = addr;
    *sizePtr = size;
    ctx.r3.u64 = X_STATUS_SUCCESS;
}

PPC_FUNC(__imp__NtFreeVirtualMemory)
{
    // (BaseAddress*, RegionSize*, FreeType, DebugMemory). A decommit keeps the
    // reservation, which here is the allocation itself.
    auto* basePtr = GuestPtr<be32>(ctx.r3.u32);
    if (!basePtr) { ctx.r3.u64 = X_STATUS_INVALID_PARAMETER; return; }
    auto* sizePtr = GuestPtr<be32>(ctx.r4.u32);
    if (!(ctx.r5.u32 & X_MEM_RELEASE)) { ctx.r3.u64 = X_STATUS_SUCCESS; return; }
    if (Guarding()) { CheckGuards(); GuardRelease(*basePtr); }
#if defined(BO1_TITLE)
    ctx.r3.u64 = kernel::FreeVirtual(*basePtr) ? X_STATUS_SUCCESS : X_STATUS_INVALID_PARAMETER;
#else
    ctx.r3.u64 = kernel::FreeGuest(*basePtr) ? X_STATUS_SUCCESS : X_STATUS_INVALID_PARAMETER;
#endif
}

PPC_FUNC(__imp__NtQueryVirtualMemory)
{
    // X_MEMORY_BASIC_INFORMATION; report the whole heap as committed and RW.
    auto* info = GuestPtr<be32>(ctx.r4.u32);
    if (info)
    {
#if defined(BO1_TITLE)
        info[0] = guest::kVirtualBase;                    // BaseAddress
        info[1] = guest::kVirtualBase;                    // AllocationBase
        info[2] = 0x04;                                   // AllocationProtect = PAGE_READWRITE
        info[3] = guest::kVirtualEnd - guest::kVirtualBase; // RegionSize
#else
        info[0] = guest::kHeapBase;                       // BaseAddress
        info[1] = guest::kHeapBase;                       // AllocationBase
        info[2] = 0x04;                                   // AllocationProtect = PAGE_READWRITE
        info[3] = guest::kHeapEnd - guest::kHeapBase;      // RegionSize
#endif
        info[4] = 0x1000;                                 // State = MEM_COMMIT
        info[5] = 0x04;                                   // Protect
        info[6] = 0x20000;                                // Type = MEM_PRIVATE
    }
    ctx.r3.u64 = X_STATUS_SUCCESS;
}

PPC_FUNC(__imp__MmAllocatePhysicalMemoryEx)
{
    uint32_t size      = ctx.r4.u32;
    uint32_t minAddr   = ctx.r6.u32;
    uint32_t maxAddr   = ctx.r7.u32;
    uint32_t alignment = ctx.r8.u32 ? ctx.r8.u32 : 0x1000;
    // The console hands physical memory out in 64 KB pages (16 MB for the
    // largest requests), so a block is never at an odd 4 KB offset whatever
    // alignment the caller asked for -- and the title relies on it. MW2 takes
    // one 444 MB block for nearly all of its memory with alignment 0x1000, and
    // on a 4 KB boundary its own sub-allocators corrupt the script compiler's
    // data during level loads (docs/runtime.md).
    constexpr uint32_t kPageAlignment = 0x10000;
    if (alignment < kPageAlignment) alignment = kPageAlignment;
    uint32_t addr = kernel::AllocatePhysical((size + 0xFFF) & ~0xFFFu, alignment);
    if (!addr)
        LOGW("MmAllocatePhysicalMemoryEx: out of physical heap (%u bytes, align %u, range %08X..%08X; %u MB already handed out)",
             size, alignment, minAddr, maxAddr,
             (kernel::PhysicalHighWater() - guest::kPhysicalBase) / (1024 * 1024));
    ctx.r3.u64 = addr;
}

PPC_FUNC(__imp__MmFreePhysicalMemory)
{
    // (Type, BaseAddress)
    kernel::FreePhysical(ctx.r4.u32);
    ctx.r3.u64 = 0;
}

// MmGetPhysicalAddress is in video.cpp, next to the Vd* calls that consume it.
#if defined(COD4_TITLE) || defined(WAW_TITLE) || defined(BO1_TITLE)
// (World at War's pool is Call of Duty 4's and is answered the same way, and
// so is Black Ops', sub_823EAEE8 in its multiplayer: with the constant answer
// its 422 MB pool ran out loading Nuketown, "Out of memory" and a restart.)
// Call of Duty 4's physical memory pool (PMem_Alloc, sub_82188600) asks what
// the page it is about to hand out is protected as, and where the answer is
// not the kind it was asked for (read-write, or write-combined for what the
// GPU reads) it starts a new 64 KB page and protects the block itself. Told
// "read-write" whatever it had set, every write-combined allocation started a
// page of its own, some 270 of them before a level is asked for and most a
// few kilobytes or less, and the 431 MB pool came 3 MB short for Charlie
// Don't Surf started from the menu: "Out of memory" and a restart of the
// title. So the kernel keeps what was set, a page of 4 KB at a time, and
// says it back.
// Only for this title: the other two were measured with the constant answer.
namespace
{
    constexpr uint32_t kReadWrite = 0x04;
    constexpr uint32_t kBankMask  = guest::kPhysicalEnd - guest::kPhysicalBase - 1;
    // 0: never set. Both windows of the bank are the same pages.
    std::atomic<uint32_t> g_protect[(guest::kPhysicalEnd - guest::kPhysicalBase) >> 12];

    bool InBank(uint32_t address) { return address >= guest::kPhysicalBase && address < 0xE0000000u; }
}

PPC_FUNC(__imp__MmQueryAddressProtect)
{
    const uint32_t address = ctx.r3.u32;
    const uint32_t set = InBank(address) ? g_protect[(address & kBankMask) >> 12].load(std::memory_order_relaxed) : 0;
    ctx.r3.u64 = set ? set : kReadWrite;
}

// (BaseAddress, Size, NewProtect)
PPC_FUNC(__imp__MmSetAddressProtect)
{
    const uint32_t address = ctx.r3.u32, size = ctx.r4.u32, protect = ctx.r5.u32;
    if (InBank(address) && size)
    {
        const uint32_t first = (address & kBankMask) >> 12;
        const uint32_t last = std::min<uint32_t>(((address & kBankMask) + size - 1) >> 12, kBankMask >> 12);
        for (uint32_t page = first; page <= last; page++) g_protect[page].store(protect, std::memory_order_relaxed);
    }
    ctx.r3.u64 = 0;
}
#else
PPC_FUNC(__imp__MmQueryAddressProtect) { ctx.r3.u64 = 0x04; }
PPC_FUNC(__imp__MmSetAddressProtect)   { ctx.r3.u64 = 0; }
#endif

PPC_FUNC(__imp__MmQueryStatistics)
{
    auto* s = GuestPtr<be32>(ctx.r3.u32);
    if (s)
    {
        uint32_t total = guest::kHeapEnd - guest::kHeapBase;
        s[1] = total;   // TotalPhysicalPages-ish; the title only sanity-checks these
        s[2] = total / 2;
    }
    ctx.r3.u64 = X_STATUS_SUCCESS;
}
