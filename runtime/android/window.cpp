// The surface the activity hands over, and its lifetime.
//
// Android destroys the surface whenever the activity leaves the foreground and
// makes a new one when it comes back. The guest knows nothing about this, and
// it is held at the pause gate meanwhile (Paused, WaitWhilePaused); the
// presenter follows the surface through it. Two rules make that safe:
//
//   * surfaceDestroyed must not return to Android until nothing holds the
//     window any more -- the Vulkan surface destroyed, the ANativeWindow
//     released. Android tears the buffer queue down behind that call, and a
//     driver still presenting into it is a crash in the driver, not in us.
//   * the presenter never blocks the guest on a window. With no surface,
//     frames are let go the moment they arrive.
#ifdef MW2_ANDROID

#include "android.h"
#include "../adaptive.h"
#include "../log.h"
#include "../gpu/vulkan/renderer.h"
#include "../kernel/kernel.h"
#include "../stutters.h"
#include "../pause_gate.h"

#include <android/native_window.h>
#include <dlfcn.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace
{
    std::mutex g_lock;
    std::condition_variable g_wake;

    ANativeWindow* g_window = nullptr;      // one reference, held by this file
    uint32_t g_width = 0, g_height = 0;
    double g_refreshHz = 60.0;

    std::atomic<uint64_t> g_generation{ 0 };   // bumped whenever the surface changes
    std::atomic<uint32_t> g_holders{ 0 };      // presenter references outstanding
    bool g_awaitingRelease = false;            // surfaceDestroyed is waiting
    // Closed while the activity is not in front: the title's frame loop and
    // the mixer stop at it (WaitWhilePaused), so a game left in the
    // background takes no processor. Modern Warfare 3's multiplayer took
    // 240% of an AYN Thor's behind another app, rendering frames nobody saw.
    PauseGate g_pause;
    std::atomic<bool> g_running{ true };

    // The surface's vote for the display's rate: the one that goes with
    // MW2_FPS_LIMIT, so a 120 Hz panel runs at 120 for a limit of 120 and may
    // drop to 60 for one of 60 -- or stays at 120 for it, where the slower
    // mode has cost the sound or would (adaptive::DisplayRate).
    // The system weighs it with the user's setting, the battery and the heat,
    // and may not grant it; what the display then runs at reaches us through
    // SetRefreshHz. ANativeWindow_setFrameRate came with Android 11 and the
    // app runs on 8, so it is looked up and not linked.
    void VoteFrameRate(ANativeWindow* window)
    {
        using SetFrameRate = int32_t (*)(ANativeWindow*, float, int8_t);
        static const SetFrameRate setFrameRate = [] {
            void* library = dlopen("libnativewindow.so", RTLD_NOW);
            return library ? reinterpret_cast<SetFrameRate>(dlsym(library, "ANativeWindow_setFrameRate"))
                           : nullptr;
        }();
        if (!setFrameRate) return;
        // ANATIVEWINDOW_FRAME_RATE_COMPATIBILITY_DEFAULT: a game's frames,
        // which may be shown at a multiple of the rate; FIXED_SOURCE is for video.
        constexpr int8_t kCompatibilityDefault = 0;
        // A limit of 0 is no limit, and 0 here is no preference.
        const float rate = float(adaptive::DisplayRate());
        const int32_t result = setFrameRate(window, rate, kCompatibilityDefault);
        if (result) LOGW("android: the surface's frame rate vote of %.0f was refused (%d)", rate, result);
        else LOGI("android: the surface votes for a display rate of %.0f", rate);
    }
}

uint64_t android::WindowGeneration() { return g_generation.load(std::memory_order_acquire); }

ANativeWindow* android::AcquireWindow()
{
    std::lock_guard lock(g_lock);
    if (!g_window) return nullptr;
    ANativeWindow_acquire(g_window);
    g_holders.fetch_add(1, std::memory_order_relaxed);
    return g_window;
}

void android::ReleaseWindow(ANativeWindow* window)
{
    if (!window) return;
    ANativeWindow_release(window);
    {
        std::lock_guard lock(g_lock);
        if (g_holders.load(std::memory_order_relaxed) > 0)
            g_holders.fetch_sub(1, std::memory_order_relaxed);
    }
    g_wake.notify_all();
}

bool android::WaitForWindow(int milliseconds)
{
    std::unique_lock lock(g_lock);
    if (g_window) return true;
    if (milliseconds < 0)
    {
        g_wake.wait(lock, [] { return g_window != nullptr || !g_running.load(); });
        return g_window != nullptr;
    }
    g_wake.wait_for(lock, std::chrono::milliseconds(milliseconds),
                    [] { return g_window != nullptr || !g_running.load(); });
    return g_window != nullptr;
}

void android::WindowSize(uint32_t& width, uint32_t& height)
{
    std::lock_guard lock(g_lock);
    width = g_width;
    height = g_height;
}

double android::RefreshHz()
{
    std::lock_guard lock(g_lock);
    return g_refreshHz;
}

bool android::Paused() { return g_pause.Closed(); }

// Other players are in this game with the player (kernel::OthersHeard): a
// game held while they play is a host gone or a player timed out, and their
// match ends with it. Five seconds is many of a match's or a lobby's packets.
bool android::OnlineWithOthers() { return kernel::OthersHeard(5.0); }

bool android::WaitWhilePaused(bool evenOnline)
{
    if (!g_pause.Closed()) return false;
    if (!evenOnline && OnlineWithOthers()) return false;
    return g_pause.Wait();
}

void android::PaceWhileAway()
{
    // A game kept running for the others has nobody to draw for: ten frames
    // a second keep its simulation and its packets going, with a fraction
    // of the drawing of play.
    constexpr auto kFrame = std::chrono::milliseconds(100);
    static thread_local std::chrono::steady_clock::time_point next{};
    if (!g_pause.Closed()) return;
    const auto now = std::chrono::steady_clock::now();
    if (now < next) std::this_thread::sleep_until(next);
    next = std::max(now, next) + kFrame;
}

bool android::Running() { return g_running.load(std::memory_order_relaxed); }

void android::WindowReleased()
{
    {
        std::lock_guard lock(g_lock);
        g_awaitingRelease = false;
    }
    g_wake.notify_all();
}

// ---- called from jni.cpp --------------------------------------------------
namespace android::detail
{
    // A new surface, or the same one at another size.
    void SetWindow(ANativeWindow* window, uint32_t width, uint32_t height, double refreshHz)
    {
        {
            std::lock_guard lock(g_lock);
            if (g_window && g_window != window)
            {
                ANativeWindow_release(g_window);
                g_window = nullptr;
            }
            if (window && window != g_window) ANativeWindow_acquire(window);
            g_window = window;
            g_width = width;
            g_height = height;
            if (refreshHz > 20.0 && refreshHz < 500.0) g_refreshHz = refreshHz;
            g_generation.fetch_add(1, std::memory_order_release);
        }
        g_wake.notify_all();
        LOGI("android: surface %p, %ux%u at %.2f Hz", (void*)window, width, height, refreshHz);
        if (window) VoteFrameRate(window);
    }

    // surfaceDestroyed: the window goes away, and this waits for whoever is
    // presenting to let go of it. The timeout is a safety net -- a presenter
    // stuck in the driver must not hang the UI thread, because Android kills
    // an application that stops answering.
    void DestroyWindow()
    {
        // A game swiped away or left in the background is killed without
        // another word: this is the last moment to keep what it compiled.
        vk::renderer::SaveCaches();
        ANativeWindow* going = nullptr;
        {
            std::lock_guard lock(g_lock);
            going = g_window;
            g_window = nullptr;
            g_width = g_height = 0;
            g_awaitingRelease = g_holders.load(std::memory_order_relaxed) > 0;
            g_generation.fetch_add(1, std::memory_order_release);
        }
        g_wake.notify_all();

        std::unique_lock lock(g_lock);
        if (g_awaitingRelease)
        {
            const bool letGo = g_wake.wait_for(lock, std::chrono::seconds(3), [] {
                return !g_awaitingRelease && g_holders.load(std::memory_order_relaxed) == 0;
            });
            if (!letGo)
                LOGW("android: the presenter did not let the surface go in three seconds;"
                     " tearing it down anyway");
        }
        if (going) ANativeWindow_release(going);
        LOGI("android: surface destroyed");
    }

    void SetPaused(bool paused)
    {
        // The stall watchdog must not read the pause as a hang.
        stutters::Away(paused);
        if (paused) g_pause.Close();
        else g_pause.Open();
        if (paused && OnlineWithOthers())
            LOGI("android: paused; other players are in this game, so it goes on at ten frames a second,"
                 " unseen and unheard, until they are gone");
        else
            LOGI("android: %s", paused ? "paused" : "resumed");
    }

    void SetRunning(bool running)
    {
        g_running.store(running, std::memory_order_relaxed);
        // A run that ends holds nobody: what stops it is the process ending.
        if (!running) g_pause.Release();
        g_wake.notify_all();
    }

    // The display's mode changed under the surface (the app's display
    // listener); the presenter reads it at its next frame.
    // The limit is another one (frame_rate::SetLimit): the surface votes
    // for the display rate that goes with it.
    void VoteAgain()
    {
        std::lock_guard lock(g_lock);
        if (g_window) VoteFrameRate(g_window);
    }

    void SetRefreshHz(double hz)
    {
        if (hz <= 20.0 || hz >= 500.0) return;
        {
            std::lock_guard lock(g_lock);
            if (hz == g_refreshHz) return;
            g_refreshHz = hz;
        }
        LOGI("android: the display now runs at %.2f Hz", hz);
    }
}

#endif  // MW2_ANDROID
