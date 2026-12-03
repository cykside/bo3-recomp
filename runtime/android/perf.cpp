// Making a phone hold 60 frames a second, and not run out of memory doing it.
//
// Three things matter on a handset and on nothing else:
//
//   * which cores the hot threads run on. A big.LITTLE scheduler will happily
//     leave the guest's main thread on a 1.8 GHz little core while four
//     performance cores idle, and the frame time doubles. The threads that
//     must not be late say so.
//   * how much memory the renderer is allowed to hold. The desktop default --
//     half the device's memory, up to 2 GB -- is most of a 4 GB phone, and the
//     kernel kills the process rather than the cache evicting.
//   * what to give back when Android asks. onTrimMemory is the only warning
//     before the low-memory killer, and a texture cache that answers it lives.
#ifdef MW2_ANDROID

#include "android.h"
#include "../env.h"
#include "../log.h"
#include "../gpu/vulkan/texture_cache.h"
#include "../gpu/vulkan/renderer.h"

#include <malloc.h>
#include <pthread.h>
#include <sched.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

namespace
{
    std::once_flag g_cpusOnce;
    cpu_set_t g_bigCores;
    cpu_set_t g_allCores;
    uint32_t g_bigCoreCount = 0;
    uint32_t g_coreCount = 0;

    uint64_t ReadNumber(const char* path)
    {
        FILE* file = std::fopen(path, "r");
        if (!file) return 0;
        unsigned long long value = 0;
        if (std::fscanf(file, "%llu", &value) != 1) value = 0;
        std::fclose(file);
        return uint64_t(value);
    }

    // The cores that do the heavy work. cpu_capacity is the kernel's own
    // measure of how strong a core is (0..1024) and tells big from little
    // cores even when their clocks are close: a 2.0 GHz Cortex-A55 and a
    // 2.2 GHz Cortex-A76 differ by 9% in clock but by 2.7x in capacity. The
    // big group is everything above the largest drop in capacity, which keeps
    // prime and performance cores of 2+2+4 and 1+3+4 clusters together.
    // Without cpu_capacity, fall back to the clock speed.
    void FindCores()
    {
        CPU_ZERO(&g_bigCores);
        CPU_ZERO(&g_allCores);
        g_bigCoreCount = 0;
        const long configured = sysconf(_SC_NPROCESSORS_CONF);
        g_coreCount = uint32_t(std::clamp<long>(configured, 1, CPU_SETSIZE));

        std::vector<uint64_t> maximum(g_coreCount, 0);
        std::vector<uint64_t> capacity(g_coreCount, 0);
        uint64_t fastest = 0;
        bool haveCapacity = true;
        for (uint32_t cpu = 0; cpu < g_coreCount; cpu++)
        {
            CPU_SET(int(cpu), &g_allCores);
            char path[128];
            std::snprintf(path, sizeof path,
                          "/sys/devices/system/cpu/cpu%u/cpufreq/cpuinfo_max_freq", cpu);
            maximum[cpu] = ReadNumber(path);
            fastest = std::max(fastest, maximum[cpu]);
            std::snprintf(path, sizeof path,
                          "/sys/devices/system/cpu/cpu%u/cpu_capacity", cpu);
            capacity[cpu] = ReadNumber(path);
            if (!capacity[cpu]) haveCapacity = false;
        }
        if (!fastest && !haveCapacity)
        {
            // Nothing to read (an emulator, a locked-down kernel): every
            // core is as good as the next.
            g_bigCores = g_allCores;
            g_bigCoreCount = g_coreCount;
            return;
        }

        uint64_t threshold = 0;
        if (haveCapacity)
        {
            std::vector<uint64_t> levels(capacity);
            std::sort(levels.begin(), levels.end(),
                      [](uint64_t a, uint64_t b) { return a > b; });
            levels.erase(std::unique(levels.begin(), levels.end()), levels.end());
            threshold = levels.back(); // no gap found: every core counts as big
            double worst = 0.75;       // only a drop below this counts as a gap
            for (size_t i = 0; i + 1 < levels.size(); i++)
            {
                const double ratio = double(levels[i + 1]) / double(levels[i]);
                if (ratio < worst) { worst = ratio; threshold = levels[i]; }
            }
        }
        else
        {
            threshold = fastest - fastest / 3;
        }

        const std::vector<uint64_t>& score = haveCapacity ? capacity : maximum;
        for (uint32_t cpu = 0; cpu < g_coreCount; cpu++)
            if (score[cpu] >= threshold) { CPU_SET(int(cpu), &g_bigCores); g_bigCoreCount++; }

        // At least 2 fast cores, otherwise use them all.
        if (g_bigCoreCount < 2)
        {
            g_bigCores = g_allCores;
            g_bigCoreCount = g_coreCount;
        }
        LOGI("perf: %u cores, %u of them fast (%llu kHz, picked by %s)", g_coreCount,
             g_bigCoreCount, (unsigned long long)fastest, haveCapacity ? "capacity" : "clock");
    }

    uint64_t MemInfoKB(const char* key)
    {
        FILE* file = std::fopen("/proc/meminfo", "r");
        if (!file) return 0;
        char line[256];
        const size_t length = std::strlen(key);
        uint64_t value = 0;
        while (std::fgets(line, sizeof line, file))
        {
            if (std::strncmp(line, key, length) != 0) continue;
            const char* at = line + length;
            while (*at == ':' || *at == ' ' || *at == '\t') at++;
            value = std::strtoull(at, nullptr, 10);
            break;
        }
        std::fclose(file);
        return value;
    }

    uint64_t g_fullTextureBudget = 0;

    // The guest's own 512 MB bank, its 440 MB heap and the image are not
    // negotiable; what is left over is what the renderer may cache. A sixth of
    // the device's memory keeps a 4 GB phone alive with room for the system.
    uint32_t DeviceTextureMB(uint32_t totalMB)
    {
        return totalMB >= 12000 ? 1536 : std::clamp(totalMB / 6, 128u, 1024u);
    }
}

void android::perf::PinToBigCores()
{
    std::call_once(g_cpusOnce, FindCores);
    if (g_bigCoreCount == g_coreCount) return;   // nothing to gain
    if (sched_setaffinity(0, sizeof(cpu_set_t), &g_bigCores) != 0)
        LOGW("perf: this thread could not be pinned to the fast cores");
}

void android::perf::PinToAllCores()
{
    std::call_once(g_cpusOnce, FindCores);
    sched_setaffinity(0, sizeof(cpu_set_t), &g_allCores);
}

void android::perf::RaiseThreadPriority(int tid)
{
    // -8 is what Android calls URGENT_DISPLAY: above everything the app does
    // and below the audio pipeline. An app is allowed this for its own
    // threads; where it is not, the failure is harmless.
    if (!tid) tid = int(syscall(SYS_gettid));
    if (setpriority(PRIO_PROCESS, id_t(tid), -8) != 0)
        setpriority(PRIO_PROCESS, id_t(tid), -4);
}

void android::perf::RaiseAudioPriority(int tid)
{
    // -16 is what Android calls AUDIO, which its own mixer's threads have.
    // Where an app is not allowed it, the display's is the next best.
    if (!tid) tid = int(syscall(SYS_gettid));
    if (setpriority(PRIO_PROCESS, id_t(tid), -16) != 0) RaiseThreadPriority(tid);
    LOGI("perf: an audio thread (%d) runs at priority %d", tid, getpriority(PRIO_PROCESS, id_t(tid)));
}

// The scheduler's utilization clamp (uClamp, kernel 5.3 and up): a per-task
// lower and upper bound on the performance point the scheduler runs it at,
// in 0..1024 (1024 = 100%). A thread with a high uclamp_min asks the
// scheduler to keep its frequency up rather than letting the frame loop
// drift onto a slow core's clock, which is what keeps a 60 or 30 fps run
// even on a phone that would otherwise let the hot thread's frequency fall
// and rise with the scheduler's estimate of its load. It is the kernel's
// own knob, asked of the calling thread by sched_setattr, and where the
// kernel has no CONFIG_UCLAMP_TASK the syscall fails harmlessly and the run
// is exactly as it was. Opt-in (MW2_UCLAMP), for a device whose kernel has
// it; MW2_UCLAMP_MIN / MW2_UCLAMP_MAX set the bounds in percent of 100.
void android::perf::ApplyUclamp()
{
    if (!env::Flag("MW2_UCLAMP")) return;

    uint32_t minPct = uint32_t(env::Number("MW2_UCLAMP_MIN", 85));
    uint32_t maxPct = uint32_t(env::Number("MW2_UCLAMP_MAX", 100));
    minPct = std::clamp(minPct, 0u, 100u);
    maxPct = std::clamp(maxPct, 0u, 100u);
    if (minPct > maxPct)
    {
        LOGW("perf: uClamp min %u is over max %u; uClamp is left alone", minPct, maxPct);
        return;
    }

    // struct sched_attr as include/uapi/linux/sched/types.h defines it, the
    // VER1 form with the utilization hints (SCHED_ATTR_SIZE_VER1, 56 bytes):
    // size, policy, flags, nice, priority, runtime, deadline, period, then
    // util_min, util_max. The flags are SCHED_FLAG_UTIL_CLAMP_MIN (0x20) and
    // SCHED_FLAG_UTIL_CLAMP_MAX (0x40). The field order and widths are the
    // kernel ABI and must not be rearranged.
    struct Attr
    {
        uint32_t size;       // 0
        uint32_t policy;     // 4
        uint64_t flags;      // 8
        int32_t nice;        // 16  (sched_nice, SCHED_OTHER/BATCH)
        uint32_t priority;   // 20  (sched_priority, must be 0 for SCHED_OTHER)
        uint64_t runtime;    // 24  (SCHED_DEADLINE only)
        uint64_t deadline;   // 32  (SCHED_DEADLINE only)
        uint64_t period;     // 40  (SCHED_DEADLINE only)
        uint32_t utilMin;    // 48  (sched_util_min)
        uint32_t utilMax;    // 52  (sched_util_max)
    } attr = {};
    attr.size = uint32_t(sizeof attr);        // 56, the VER1 size
    attr.policy = 0;                           // SCHED_OTHER
    attr.flags = 0x20 | 0x40;                  // util clamp min | max
    attr.utilMin = minPct * 1024 / 100;        // percent to 0..1024
    attr.utilMax = maxPct * 1024 / 100;

    // pid 0 is the calling thread; the flags argument is 0 (sched_flags in
    // the structure carries the util-clamp flags).
    const long rc = syscall(__NR_sched_setattr, 0, &attr, 0);
    if (rc != 0)
    {
        LOGW("perf: uClamp was not applied (errno %d): this kernel has no task"
             " uclamp (CONFIG_UCLAMP_TASK); the run is as it was", errno);
        return;
    }
    LOGI("perf: uClamp on the game thread: min %u%%, max %u%% (util %u/%u)",
         minPct, maxPct, attr.utilMin, attr.utilMax);
}

uint32_t android::perf::TotalMemoryMB() { return uint32_t(MemInfoKB("MemTotal") / 1024); }

uint32_t android::perf::AvailableMemoryMB()
{
    const uint64_t available = MemInfoKB("MemAvailable");
    return uint32_t((available ? available : MemInfoKB("MemFree")) / 1024);
}

const char* android::perf::AdrenoModel()
{
    static const std::string model = [] {
        char text[64] = {};
        if (FILE* file = std::fopen("/sys/class/kgsl/kgsl-3d0/gpu_model", "r"))
        {
            if (!std::fgets(text, sizeof text, file)) text[0] = 0;
            std::fclose(file);
        }
        text[std::strcspn(text, "\r\n")] = 0;
        return std::string(text);
    }();
    return model.c_str();
}

uint32_t android::perf::MaliCores()
{
    static const uint32_t cores = [] {
        char text[96] = {};
        if (FILE* file = std::fopen("/sys/class/misc/mali0/device/gpuinfo", "r"))
        {
            if (!std::fgets(text, sizeof text, file)) text[0] = 0;
            std::fclose(file);
        }
        unsigned count = 0;
        const char* const at = std::strstr(text, " cores");
        if (!at || std::strncmp(text, "Mali", 4) != 0) return 0u;
        const char* number = at;
        while (number > text && number[-1] >= '0' && number[-1] <= '9') number--;
        if (std::sscanf(number, "%u", &count) != 1) return 0u;
        return uint32_t(count);
    }();
    return cores;
}

bool android::perf::Adreno6xx() { return std::strncmp(AdrenoModel(), "Adreno6", 7) == 0; }

bool android::perf::Adreno6xxGen1()
{
    const char* model = AdrenoModel();
    // The a6xx gen1 table's entries: 615, 616, 618, 619. The model names
    // them without a vendor suffix and with the number wherever the device
    // puts the space ("Adreno 618" or "Adreno618"); the first digits after
    // "Adreno6" are the number.
    const char* at = model;
    while (*at && (*at < '0' || *at > '9')) at++;
    if (*at < '0' || *at > '9') return false;
    unsigned number = 0;
    while (*at >= '0' && *at <= '9') { number = number * 10 + unsigned(*at - '0'); at++; }
    return number >= 615 && number <= 619;
}

double android::perf::AdrenoClockShare()
{
    static const double most = [] {
        double hz = 0;
        if (FILE* file = std::fopen("/sys/class/kgsl/kgsl-3d0/max_gpuclk", "r"))
        {
            if (std::fscanf(file, "%lf", &hz) != 1) hz = 0;
            std::fclose(file);
        }
        return hz;
    }();
    if (most <= 0) return 1.0;
    double now = 0;
    if (FILE* file = std::fopen("/sys/class/kgsl/kgsl-3d0/gpuclk", "r"))
    {
        if (std::fscanf(file, "%lf", &now) != 1) now = 0;
        std::fclose(file);
    }
    return now > 0 && now < most ? now / most : 1.0;
}

// The instant-boot shader budget, sized for this device. A weak phone keeps
// the conservative default (15 pipelines / 250 ms: sub-2-second boot); a
// strong one compiles more up front and finishes warming sooner. Overridable
// for testing: MW2_PREWARM_MAX / MW2_PREWARM_MS, either one alone leaving the
// other at its tier.
void android::perf::PrewarmBudget(uint32_t& maxSync, uint32_t& deadlineMs)
{
    std::call_once(g_cpusOnce, FindCores);
    const uint32_t totalMB = TotalMemoryMB();
    // An Adreno 6xx gen1 (615-619) keeps about a quarter of a Snapdragon
    // 865's graphics chip: its shaders compile slower and its driver throttles
    // sooner, so the conservative tier is the right one whatever its RAM.
    // The tier is sized by what the device can hold, not by its memory alone.
    if (Adreno6xxGen1())                        { maxSync = 15; deadlineMs = 250; }
    else if (totalMB >= 8000 && g_bigCoreCount >= 4) { maxSync = 40; deadlineMs = 600; }
    else if (totalMB >= 6000)                   { maxSync = 25; deadlineMs = 400; }
    else                                        { maxSync = 15; deadlineMs = 250; }
    const uint64_t overrideMax = env::Number("MW2_PREWARM_MAX");
    const uint64_t overrideMs = env::Number("MW2_PREWARM_MS");
    if (overrideMax) maxSync = uint32_t(std::min<uint64_t>(overrideMax, 5000));
    if (overrideMs) deadlineMs = uint32_t(std::min<uint64_t>(overrideMs, 60000));
    LOGI("perf: prewarm budget %u pipelines / %u ms (%u MB RAM, %u fast cores)",
         maxSync, deadlineMs, totalMB, g_bigCoreCount);
}

// The defaults the renderer reads out of the environment, sized for this
// device. Set with overwrite = 0, so anything the player chose in the app
// wins.
void android::perf::ApplyMemoryDefaults()
{
    const uint32_t totalMB = TotalMemoryMB();
    const Paths& paths = GetPaths();

    const uint32_t textureMB = DeviceTextureMB(totalMB);
    char text[32];
    std::snprintf(text, sizeof text, "%u", textureMB);
    setenv("MW2_TEXTURE_BUDGET_MB", text, 0);

    // The upload arena is committed up front, so it is 512 MB of resident
    // memory on a device that does not have it to spare. A phone sold as
    // 8 GB counts 7.4 to 7.7 of them.
    const uint32_t arenaMB = totalMB >= 7000 ? 384u : totalMB >= 6000 ? 256u : 192u;
    std::snprintf(text, sizeof text, "%u", arenaMB);
    setenv("MW2_ARENA_MB", text, 0);

    // The arena has a floor -- a frame that runs out of it draws nothing from
    // the point it ran out -- but the shadow behind it does not: it is 512 MB
    // in the same buffer, and it is a cache, so without it a draw copies its
    // vertex data again (slower, and nothing else). On a six-gigabyte phone
    // that half-gigabyte is most of what the killer would otherwise count, and
    // it is asked for before the first frame. A variable already set wins, so
    // a device with room to spare keeps it.
    if (totalMB <= 6000) setenv("MW2_NO_SHADOW", "1", 0);

    // Multisampling is the single most expensive thing a mobile GPU can be
    // asked for, and the title asks for 2x and 4x by default.
    setenv("MW2_NO_MSAA", "1", 0);

    if (!paths.external.empty())
    {
        const std::string shaders = paths.external + "/shader_cache.bin";
        setenv("MW2_SHADER_CACHE", shaders.c_str(), 0);
    }
    else if (!paths.files.empty())
    {
        const std::string shaders = paths.files + "/shader_cache.bin";
        setenv("MW2_SHADER_CACHE", shaders.c_str(), 0);
    }
    if (!paths.files.empty())
    {
        const std::string pipeline = paths.files + "/pipeline.cache";
        setenv("MW2_PIPELINE_CACHE", pipeline.c_str(), 0);
    }

    const char* activeBudget = std::getenv("MW2_TEXTURE_BUDGET_MB");
    const uint32_t loggedTextureMB = activeBudget ? uint32_t(std::strtoul(activeBudget, nullptr, 10)) : textureMB;
    LOGI("perf: %u MB of memory, %u MB free; textures %u MB (budget), arena %u MB", totalMB,
         AvailableMemoryMB(), loggedTextureMB, arenaMB);
}

// ComponentCallbacks2: 5 RUNNING_MODERATE, 10 RUNNING_LOW, 15 RUNNING_CRITICAL,
// 20 UI_HIDDEN, 40 BACKGROUND, 60 MODERATE, 80 COMPLETE.
// Back to what the device was judged able to hold. Called when a run
// resumes: a budget cut under pressure has to be given back, or the cut is
// permanent and every texture is uploaded again on every draw.
void android::perf::RestoreMemory()
{
    if (!g_fullTextureBudget) return;
    if (vk::textures::Budget() >= g_fullTextureBudget) return;
    vk::textures::SetBudget(g_fullTextureBudget);
    LOGI("perf: the texture budget is back to %llu MB",
         (unsigned long long)(g_fullTextureBudget >> 20));
}

// The whole budget is this one from now on: what a trim cuts from and what
// coming back restores.
void android::perf::SetTextureBudgetMB(uint32_t megabytes)
{
    const uint32_t wanted = megabytes ? megabytes : DeviceTextureMB(TotalMemoryMB());
    g_fullTextureBudget = uint64_t(wanted) << 20;
    vk::textures::SetBudget(g_fullTextureBudget);
    LOGI("perf: the texture budget is now %u MB", wanted);
}

void android::perf::TrimMemory(int level)
{
    vk::renderer::SaveCaches();
    const uint64_t budget = vk::textures::Budget();
    if (budget && !g_fullTextureBudget) g_fullTextureBudget = budget;

    // TRIM_MEMORY_UI_HIDDEN is 20 and says the window went away, not that
    // memory is short -- and it arrives every time the player switches away
    // for a moment. Read as pressure, it quartered the texture cache on a
    // phone with four gigabytes free, and nothing put it back: the run came
    // out of the pause uploading every texture it drew, for ever. The levels
    // that mean pressure while running are 5, 10 and 15; the ones above are
    // about where the process sits in the list of things to kill.
    if (level == 20)
    {
        LOGI("perf: the window is hidden (level 20); that is not memory pressure,"
             " the texture budget is left alone");
        return;
    }

    if (level >= 15)
    {
        // The system is about to start killing processes. A quarter of the
        // budget is enough for what is on screen; the rest is uploaded again
        // when it is next drawn.
        if (g_fullTextureBudget) vk::textures::SetBudget(std::max<uint64_t>(g_fullTextureBudget / 4, 64ull << 20));
        LOGW("perf: the system asked for memory back (level %d); the texture budget is now %llu MB",
             level, (unsigned long long)(vk::textures::Budget() >> 20));
    }
    else if (level >= 10)
    {
        if (g_fullTextureBudget) vk::textures::SetBudget(std::max<uint64_t>(g_fullTextureBudget / 2, 96ull << 20));
        LOGI("perf: memory is short (level %d); the texture budget is now %llu MB", level,
             (unsigned long long)(vk::textures::Budget() >> 20));
    }
    else if (g_fullTextureBudget)
    {
        vk::textures::SetBudget(g_fullTextureBudget);
    }

    // Bionic keeps freed pages around rather than returning them to the
    // kernel; this hands them back. The option is bionic's own, so it is
    // asked for only where it exists.
#if defined(M_PURGE)
    mallopt(M_PURGE, 0);
#endif
}

#endif  // MW2_ANDROID
