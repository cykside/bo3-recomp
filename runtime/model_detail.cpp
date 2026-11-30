// MW2_LOD_BIAS=<1 to 8>: how many times nearer than on the console a model
// changes to its coarser meshes. 1, and unset, is the console's.
//
// A model carries up to four meshes, each with the distance it is drawn
// within, and XModelGetLodForDist picks one: the first whose distance the
// model's own (scaled for the field of view by its callers) is under. The
// title registers the PC game's settings for this -- r_highLodDist,
// r_mediumLodDist, r_lowLodDist, r_lowestLodDist and r_forceLod, cheats all
// (R_RegisterDvars, sub_823A2F98 in the disc's campaign) -- but what they
// would set, XModelSetTestLods (sub_82300BC8), is a lone `blr` in the
// console's build: forcing the lowest mesh with them draws the same indices
// as before. The PC's r_lodScaleRigid and r_lodBiasRigid are not in the
// executables at all. So the choice is made here, where every caller passes:
// the first of the function's two distances, the one the meshes are compared
// with, is multiplied. The second, which only decides whether a model beyond
// its last mesh's distance is drawn at all, is left alone, so nothing
// disappears sooner than on the console and what a player can see of another
// is the same on every device in a match.
#include <ppc_recomp_shared.h>
#include "title.h"
#include "env.h"
#include "live_options.h"
#include "log.h"

#include <atomic>

#ifdef T_XModelGetLodForDist

namespace
{
    constexpr double kConsole = 1.0, kMost = 8.0;
    // 0 until the switch has been read.
    std::atomic<double> g_bias{ 0.0 };

    double Given(double asked)
    {
        if (!(asked >= kConsole && asked <= kMost))
        {
            LOGW("detail: MW2_LOD_BIAS is from 1 to 8, not %g", asked);
            return kConsole;
        }
        if (asked != kConsole)
            LOGI("detail: a model changes to its coarser meshes %g times nearer than on the console (MW2_LOD_BIAS)", asked);
        return asked;
    }

    double Bias()
    {
        double bias = g_bias.load(std::memory_order_relaxed);
        if (bias != 0.0) return bias;
        const double given = Given(env::Real("MW2_LOD_BIAS", kConsole));
        // A bias set while this read the switch is the newer of the two.
        return g_bias.compare_exchange_strong(bias, given, std::memory_order_relaxed) ? given : bias;
    }
}

// (model, the distance its meshes are compared with, the distance its last
// mesh is culled by) -> the mesh, or -1 for none
GUEST_HOOK(T_XModelGetLodForDist)
{
    ctx.f1.f64 *= Bias();
    GUEST_ORIG(T_XModelGetLodForDist)(ctx, base);
}

bool live::SetDetailBias(double bias)
{
    g_bias.store(Given(bias), std::memory_order_relaxed);
    return true;
}

void live::DetailAtPresent() {}

#elif defined(COD4_TITLE)

// Call of Duty 4 has the PC game's two settings, r_lodScaleRigid and
// r_lodScaleSkinned, and reads them. They are cheats, which the console of a
// game started without `devmap` refuses, so the values are written where the
// title keeps them: the two dvars are found by their names in the
// executable's own data, once, and are what the bias says from then on --
// looked at once a present, since the title puts a cheat back to its default
// when a level starts.
//
// A small graphics chip (render::SmallGpu) is given 3 where nothing asks for
// more: its scene is 768x432 and drawn at 58% of that under load, 445
// pixels across where the console's is 1,024, so a model is 2.3 times
// smaller on it and its coarser mesh is as many pixels wrong as the
// console's at a third of the distance. The Bog's opening view on a K56
// (Mali-G57, one shader core): 4,600 draws and 37.3 ms of the chip a frame
// at 1, 3,500 and 35.3 at 2, 34.1 at 3; 25.8, 28.2 and 29.4 frames a second.
#include "guest_memory.h"
#include "render_size.h"

#include <cstring>

namespace
{
    constexpr double kConsole = 1.0, kMost = 8.0;
    std::atomic<double> g_bias{ 0.0 };
    // A dvar: its name, description, flags and type, then its value now,
    // the one latched and the one it resets to, 16 bytes each.
    constexpr uint32_t kName = 0, kCurrent = 12, kLatched = 28, kReset = 44;
    constexpr uint32_t kImage = 0x82000000u;

    constexpr double kSmallChip = 3.0;

    // What is asked for, or a small chip's where that is the console's.
    double Given(double asked)
    {
        if (!(asked >= kConsole && asked <= kMost))
        {
            LOGW("detail: MW2_LOD_BIAS is from 1 to 8, not %g", asked);
            asked = kConsole;
        }
        return asked == kConsole && render::SmallGpu() ? kSmallChip : asked;
    }

    double Bias()
    {
        double bias = g_bias.load(std::memory_order_relaxed);
        if (bias != 0.0) return bias;
        const double given = Given(env::Real("MW2_LOD_BIAS", kConsole));
        return g_bias.compare_exchange_strong(bias, given, std::memory_order_relaxed) ? given : bias;
    }

    float AsFloat(uint32_t bits) { float f; std::memcpy(&f, &bits, 4); return f; }
    uint32_t Bits(float f) { uint32_t u; std::memcpy(&u, &f, 4); return u; }

    // The dvar named `name`: the name is found in the image, then the one
    // word of the image that points at it and begins a float dvar whose
    // three values are one and the same. 0 when there is none yet.
    uint32_t Find(uint8_t* base, const char* name)
    {
        // The image's size, from its PE header (little-endian, as built).
        const uint8_t* const image = base + kImage;
        if (std::memcmp(image, "MZ", 2) != 0) return 0;
        uint32_t pe = 0, size = 0;
        std::memcpy(&pe, image + 0x3C, 4);
        if (pe > 0x1000) return 0;
        std::memcpy(&size, image + pe + 24 + 56, 4);
        if (size < 0x100000 || size > 0x08000000) return 0;
        const size_t length = std::strlen(name) + 1;
        uint32_t text = 0;
        // The name is among the image's constants, which come first.
        for (uint32_t at = 0x400; at + length <= size && at < 0x00080000; at++)
            if (image[at] == uint8_t(name[0]) && std::memcmp(image + at, name, length) == 0 &&
                (at == 0 || image[at - 1] == 0))
            {
                text = kImage + at;
                break;
            }
        if (!text) return 0;
        // The dvars are in the image's .data, which is all there.
        uint16_t sections = 0, optional = 0;
        std::memcpy(&sections, image + pe + 6, 2);
        std::memcpy(&optional, image + pe + 20, 2);
        uint32_t from = 0, to = 0;
        for (uint32_t i = 0; i < sections && i < 32; i++)
        {
            const uint8_t* const section = image + pe + 24 + optional + 40 * i;
            if (std::memcmp(section, ".data\0\0\0", 8) != 0) continue;
            uint32_t span = 0, address = 0;
            std::memcpy(&span, section + 8, 4);
            std::memcpy(&address, section + 12, 4);
            if (address < size && span <= size - address) { from = address & ~3u; to = address + span; }
        }
        for (uint32_t at = from; at + 64 <= to; at += 4)
        {
            const uint32_t dvar = kImage + at;
            if (PPC_LOAD_U32(dvar + kName) != text) continue;
            const float now = AsFloat(PPC_LOAD_U32(dvar + kCurrent));
            const float latched = AsFloat(PPC_LOAD_U32(dvar + kLatched));
            const float reset = AsFloat(PPC_LOAD_U32(dvar + kReset));
            if (reset == 1.0f && now >= 1.0f && now <= float(kMost) && latched == now) return dvar;
        }
        return 0;
    }
}

void live::DetailAtPresent()
{
    static uint32_t dvars[2]{};
    static uint32_t tries = 0, presents = 0;
    // Twice a second or so: the search is of the whole image, and a level's
    // start is not a frame anybody counts.
    if (presents++ % 32) return;
    const double bias = Bias();
    uint8_t* const base = guest::Base();
    if (!dvars[0] && tries < 64)
    {
        if (bias == kConsole) return;   // nothing to write: the title's own
        tries++;
        dvars[0] = Find(base, "r_lodScaleRigid");
        dvars[1] = dvars[0] ? Find(base, "r_lodScaleSkinned") : 0;
        if (dvars[0] && dvars[1])
            LOGI("detail: a model changes to its coarser meshes %g times nearer than on the console"
                 " (r_lodScaleRigid and r_lodScaleSkinned; MW2_LOD_BIAS, or a small graphics chip's %g)",
                 bias, kSmallChip);
        else
        {
            dvars[0] = dvars[1] = 0;
            if (tries == 64) LOGW("detail: the title's r_lodScaleRigid and r_lodScaleSkinned were not found; MW2_LOD_BIAS does nothing");
        }
    }
    if (!dvars[0]) return;
    for (const uint32_t dvar : dvars)
        if (AsFloat(PPC_LOAD_U32(dvar + kCurrent)) != float(bias))
        {
            PPC_STORE_U32(dvar + kCurrent, Bits(float(bias)));
            PPC_STORE_U32(dvar + kLatched, Bits(float(bias)));
        }
}

bool live::SetDetailBias(double bias)
{
    if (!(bias >= kConsole && bias <= kMost)) return false;
    g_bias.store(Given(bias), std::memory_order_relaxed);
    return true;
}

#else

bool live::SetDetailBias(double) { return false; }
void live::DetailAtPresent() {}

#endif
