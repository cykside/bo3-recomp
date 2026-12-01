#pragma once
#include <cstdint>
#include <cstddef>

// The recompiled code addresses memory as a 32-bit offset from a single host
// base pointer, so the whole guest address space is one reservation.
//
// Layout (guest addresses):
//   0x82000000 .. 0x83F00000   XEX image            (PPC_IMAGE_BASE + PPC_IMAGE_SIZE)
//   0x83F00000 .. +CODE_SIZE*2 function lookup table (see PPC_LOOKUP_FUNC)
//   0x84600000 .. 0xA0000000   general heap         (NtAllocateVirtualMemory)
//   0xA0000000 .. 0xC0000000   "physical" heap      (MmAllocatePhysicalMemoryEx)
//   0xC0000000 .. 0xE0000000   the same memory again, through the second aperture
//
// The physical range is exactly 512 MB -- the console's whole RAM -- because
// the title turns a virtual address into a physical one by masking off the top
// three bits, which only round-trips if the arena does not run past 0xC0000000.
//
// The console reaches that one bank through several address windows, differing
// only in page size and caching: 0xA0000000 and 0xC0000000 are the same bytes
// at the same offset, and the title uses both -- D3D9 hands the command
// processor addresses formed as (address & 0x1FFFFFFF) - 0x40000000 and then
// reads its own structures back through them. So the second window has to be
// the same memory here, aliased rather than translated on access: the
// recompiled code dereferences a guest pointer directly, with nothing to hook.
namespace guest
{
#if defined(WAW_TITLE)
    // World at War's multiplayer image ends at 0x860B0000 and its lookup
    // table 0x72F588 after that; the campaign's ends at 0x84F30000, with a
    // table of 0x762D88.
    inline constexpr uint32_t kHeapBase      = 0x87000000u;
#elif defined(COD4_TITLE_MP) || defined(AW_TITLE) || defined(BO3_TITLE) || defined(BO1_TITLE)
    // (Black Ops' multiplayer image ends at 0x845F0000 and its lookup table
    // 0xAC9090 after that; the campaign's ends at 0x84070000.)
    // Call of Duty 4's multiplayer image ends at 0x853D0000 and its lookup
    // table 0x5AC988 after that. Advanced Warfare's images end at 0x84D90000
    // (the campaign) and 0x84CB0000 (the multiplayer), with tables of
    // 0xCD2C12 and 0xF0CAB0 bytes after them, the higher ending at 0x85BBCAB0.
    // Black Ops III's multiplayer image ends at 0x84970000 and its table
    // 0x1307D80 after that; the zombies' is smaller.
    inline constexpr uint32_t kHeapBase      = 0x86000000u;
#elif defined(MW3_TITLE)
    // MW3's larger image and lookup table extend past MW2's heap start.
    inline constexpr uint32_t kHeapBase      = 0x85000000u;
#else
    inline constexpr uint32_t kHeapBase      = 0x84600000u;
#endif
    inline constexpr uint32_t kHeapEnd       = 0xA0000000u;
    inline constexpr uint32_t kPhysicalBase  = 0xA0000000u;
    inline constexpr uint32_t kPhysicalEnd   = 0xC0000000u;
    inline constexpr uint32_t kApertureBase  = 0xC0000000u;   // the same memory again

#if defined(BO1_TITLE)
    // Black Ops' virtual memory (NtAllocateVirtualMemory) is where the
    // console has it, below 0x80000000, and not in the general heap: the
    // title keeps a ragdoll's body, a pointer into such memory, as its
    // "handle" and asks whether there is one with a signed "handle > 0" (five
    // places, the pose's controllers sub_821AB308 among them). With the body
    // in the general heap the answer was no, the ragdoll never wrote the
    // skeleton, and a dead soldier stood in his model's bind pose
    // (docs/BO1-BRINGUP.md). The other titles keep the heap they were tested
    // with.
    inline constexpr uint32_t kVirtualBase   = 0x40000000u;
    inline constexpr uint32_t kVirtualEnd    = 0x60000000u;
#endif

    // Reserves the 4 GiB space and commits the regions above.
    uint8_t* Initialise();
    uint8_t* Base();

    // Used for stacks and late allocations.
    bool Commit(uint32_t address, uint32_t size);
    // From the fault handler: backs a page of the space that is reserved and
    // not yet committed, as Linux does on first touch. Windows only.
    bool CommitOnTouch(const void* hostAddress);

    inline void* Translate(uint32_t address) { return Base() + address; }
}
