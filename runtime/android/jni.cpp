// What the app calls, and the thread the game runs on.
//
// Everything here is the app's side of the runtime: the activity hands over
// its surface, its touch state and its settings, and gets back a status line,
// the log and a few numbers for the overlay. Nothing in the rest of the
// runtime knows Java exists.
//
// The game runs on a thread this file makes, never on Android's main thread:
// the guest never returns, and a title that owns the UI thread is an
// application Android kills within five seconds. That thread also gets a
// stack of its own -- the recompiled PowerPC nests deeply on the host stack,
// and Android's default thread stack of one megabyte is not enough for it.
#ifdef MW2_ANDROID

#include "android.h"
#include "../run.h"
#include "../log.h"
#include "../env.h"
#include "../crash.h"
#include "../install/install.h"
#include "../gpu/vulkan/presenter.h"
#include "../gpu/vulkan/picture_probe.h"
#include "../gpu/vulkan/sharpen.h"
#include "../gpu/vulkan/texture_cache.h"
#include "../gpu/vulkan/pipeline.h"
#include "../gpu/vulkan/renderer.h"
#include "../gpu/vulkan/renderer_state.h"
#include "../console.h"
#include "../adaptive.h"
#include "../frame_rate.h"
#include "../live_options.h"
#include "../online/service.h"
#include "../kernel/kernel.h"
#if MW2_SPLIT_GAME
#include "game_library.h"
#endif

#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <jni.h>
#include <pthread.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

// Implemented in window.cpp; the app's calls land here.
namespace android::detail
{
    void SetWindow(ANativeWindow* window, uint32_t width, uint32_t height, double refreshHz);
    void DestroyWindow();
    void SetPaused(bool paused);
    void SetRunning(bool running);
    void SetRefreshHz(double hz);
    void VoteAgain();
    std::string LogTail();
}
namespace android::input::detail { void SetRumbleSink(void (*sink)(uint32_t, uint16_t, uint16_t)); }

namespace
{
    JavaVM* g_vm = nullptr;
    pthread_key_t g_envKey;
    bool g_envKeyMade = false;

    jobject g_listener = nullptr;       // a global reference; the app's callbacks
    jmethodID g_onRumble = nullptr;
    jmethodID g_onStatus = nullptr;
    jmethodID g_onNextTitle = nullptr;
    jmethodID g_onNotice = nullptr;

    android::Paths g_paths;
    std::atomic<bool> g_started{ false };
    pthread_t g_gameThread{};

    std::string g_gameFolder;

    // android::RendererFailed's sentence, the first one given.
    std::mutex g_failureLock;
    std::string g_failure;

    // ---- install progress, read by the app while the copy runs ------------
    std::mutex g_progressLock;
    std::string g_progressFile;
    uint64_t g_progressDone = 0, g_progressTotal = 0;

    // ---- frame statistics --------------------------------------------------
    std::mutex g_statsLock;
    uint64_t g_lastPresented = 0;
    std::chrono::steady_clock::time_point g_lastStatsAt{};
    float g_fps = 0;

    void DetachThread(void*)
    {
        if (g_vm) g_vm->DetachCurrentThread();
    }

    // A JNIEnv for whatever thread is asking. Guest threads are not Java
    // threads, so they are attached on first use and detached when they end,
    // which the thread-specific key's destructor does.
    JNIEnv* Env()
    {
        if (!g_vm) return nullptr;
        JNIEnv* env = nullptr;
        if (g_vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) == JNI_OK) return env;
        JavaVMAttachArgs args{ JNI_VERSION_1_6, "mw2", nullptr };
        if (g_vm->AttachCurrentThread(&env, &args) != JNI_OK) return nullptr;
        if (g_envKeyMade) pthread_setspecific(g_envKey, env);
        return env;
    }

    std::string ToString(JNIEnv* env, jstring text)
    {
        if (!env || !text) return {};
        const char* bytes = env->GetStringUTFChars(text, nullptr);
        if (!bytes) return {};
        std::string copy(bytes);
        env->ReleaseStringUTFChars(text, bytes);
        return copy;
    }

    jstring FromString(JNIEnv* env, const std::string& text)
    {
        return env->NewStringUTF(text.c_str());
    }

    // XamInputSetState reaches the app here. The last values are remembered:
    // the title sets the motors every frame, and crossing into Java sixty
    // times a second to say "still nothing" is work for no reason.
    void RumbleSink(uint32_t user, uint16_t low, uint16_t high)
    {
        static std::atomic<uint32_t> last[4]{};
        if (user >= 4) return;
        const uint32_t packed = (uint32_t(low) << 16) | high;
        if (last[user].exchange(packed, std::memory_order_relaxed) == packed) return;
        if (!g_listener || !g_onRumble) return;
        JNIEnv* env = Env();
        if (!env) return;
        env->CallVoidMethod(g_listener, g_onRumble, jint(user), jint(low), jint(high));
        if (env->ExceptionCheck()) env->ExceptionClear();
    }

    void TellTheApp(const std::string& status)
    {
        android::SetStatus(status.c_str());
        if (!g_listener || !g_onStatus) return;
        JNIEnv* env = Env();
        if (!env) return;
        jstring text = FromString(env, status);
        env->CallVoidMethod(g_listener, g_onStatus, text);
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->DeleteLocalRef(text);
    }

    void InstallReport(const char* file, uint64_t done, uint64_t total, void*)
    {
        std::lock_guard lock(g_progressLock);
        g_progressFile = file ? file : "";
        g_progressDone = done;
        g_progressTotal = total;
    }

    // ---- the game thread ---------------------------------------------------
    struct Launch { std::string image, gameRoot; };

    void* GameThread(void* argument)
    {
        std::unique_ptr<Launch> launch(static_cast<Launch*>(argument));

        // The hot thread of the whole process: the guest's main thread runs
        // the title's frame loop, and everything else waits on it.
        android::perf::PinToBigCores();
        android::perf::RaiseThreadPriority();
        android::perf::ApplyUclamp();

        char image[1024], root[1024], program[] = "mw2";
        std::snprintf(image, sizeof image, "%s", launch->image.c_str());
        std::snprintf(root, sizeof root, "%s", launch->gameRoot.c_str());
        char* argv[] = { program, image, root, nullptr };

        LOGI("android: starting the game from %s", image);
        const int result = mw2::Run(3, argv);
        LOGI("android: the run ended with %d", result);
        android::detail::SetRunning(false);
        g_started.store(false, std::memory_order_release);
        return nullptr;
    }

    bool StartGameThread(const std::string& image, const std::string& gameRoot)
    {
        pthread_attr_t attributes;
        pthread_attr_init(&attributes);
        // The recompiled code turns one PowerPC call into one host call, and
        // the title's deepest paths -- the renderer's state setup, the script
        // VM -- nest far enough that 1 MB is gone long before the frame ends.
        // 64 MB of *address space*: pages are only backed as the stack grows
        // into them, so this costs nothing until it is used.
        pthread_attr_setstacksize(&attributes, 64u << 20);
        pthread_attr_setdetachstate(&attributes, PTHREAD_CREATE_DETACHED);

        auto* launch = new Launch{ image, gameRoot };
        const int error = pthread_create(&g_gameThread, &attributes, GameThread, launch);
        pthread_attr_destroy(&attributes);
        if (error != 0)
        {
            delete launch;
            LOGE("android: the game thread would not start (%d)", error);
            return false;
        }
        return true;
    }

    const char* TitleExecutable()
    {
#if defined(BO3_TITLE_ZM)
        return "default_zm.xex";
#elif defined(MW2_TITLE_MP) || defined(MW3_TITLE_MP) || defined(COD4_TITLE_MP) || defined(AW_TITLE_MP) || defined(WAW_TITLE_MP) || defined(BO1_TITLE_MP)
        return "default_mp.xex";
#else
        return "default.xex";
#endif
    }
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*)
{
    g_vm = vm;
    g_envKeyMade = pthread_key_create(&g_envKey, DetachThread) == 0;
    return JNI_VERSION_1_6;
}

#define MW2_NATIVE(returns, name) \
    extern "C" JNIEXPORT returns JNICALL Java_com_mw2_recomp_NativeBridge_##name

// ---- start-up --------------------------------------------------------------

MW2_NATIVE(jboolean, nativeInit)(JNIEnv* env, jobject, jstring filesDir, jstring externalDir,
                                 jstring cacheDir, jstring nativeLibDir, jobject listener)
{
    g_paths.files = ToString(env, filesDir);
    g_paths.external = ToString(env, externalDir);
    g_paths.cache = ToString(env, cacheDir);
    g_paths.nativeLib = ToString(env, nativeLibDir);
    android::SetPaths(g_paths);

    if (g_listener) env->DeleteGlobalRef(g_listener);
    g_listener = listener ? env->NewGlobalRef(listener) : nullptr;
    if (g_listener)
    {
        jclass type = env->GetObjectClass(g_listener);
        g_onRumble = env->GetMethodID(type, "onRumble", "(III)V");
        g_onStatus = env->GetMethodID(type, "onStatus", "(Ljava/lang/String;)V");
        g_onNextTitle = env->GetMethodID(type, "onNextTitle", "(Ljava/lang/String;Ljava/lang/String;)V");
        g_onNotice = env->GetMethodID(type, "onNotice", "(Ljava/lang/String;)V");
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->DeleteLocalRef(type);
    }
    android::input::detail::SetRumbleSink(RumbleSink);

    // A log per process. The launcher and the run are separate processes
    // and both used to open the same file: whichever started second wiped
    // the other's, and the one that mattered -- the run's -- was always the
    // one lost.
    std::string which = "launcher";
    if (std::FILE* cmdline = std::fopen("/proc/self/cmdline", "rb"))
    {
        char name[256] = {};
        const size_t read = std::fread(name, 1, sizeof(name) - 1, cmdline);
        std::fclose(cmdline);
        if (read > 0 && std::strstr(name, ":game")) which = "game";
        // The driver self-test's process (DriverSelfTest.kt): a log of its own.
        if (read > 0 && std::strstr(name, ":drivertest")) which = "drivertest";
    }
    const std::string logPath = g_paths.files + "/" + which + ".log";
    android::OpenLogFile(logPath.c_str());
    // Everything the runtime prints rather than logs, the crash handler's
    // backtrace above all, now reaches that file instead of /dev/null.
    android::CaptureStandardStreams();
    LOGI("--- MW2 on Android ---");
#ifdef MW2_VERSION_TU0
    LOGI("android: disc version (TU0)");
#else
    LOGI("android: title update 6 (TU6)");
#endif
    LOGI("android: files %s", g_paths.files.c_str());
    LOGI("android: external %s", g_paths.external.c_str());
    return JNI_TRUE;
}

// A setting from the app, as one of the runtime's MW2_* switches. Set before
// the run starts; nothing reads them again afterwards. An empty value is the
// player's choice too -- "off" -- and is kept as an empty variable, which
// env:: reads as unset and the device defaults (perf.cpp, overwrite = 0)
// leave alone; removing it let MW2_NO_MSAA's default switch multisampling
// off for a player who had asked for it.
MW2_NATIVE(void, nativeSetOption)(JNIEnv* env, jobject, jstring key, jstring value)
{
    const std::string name = ToString(env, key);
    const std::string text = ToString(env, value);
    if (name.empty()) return;
    setenv(name.c_str(), text.c_str(), 1);
    LOGI("android: %s=%s", name.c_str(), text.c_str());
}

// One of the switches that can be given another value while the title runs
// (live_options.h): the in-game menu's. An empty value is the switch unset.
// False for a switch that is read once, at the start of a run, and for a
// title that has not got it: the app then says the change waits for the next
// start. The environment is not written, which other threads are reading.
MW2_NATIVE(jboolean, nativeApplyOption)(JNIEnv* env, jobject, jstring key, jstring value)
{
    const std::string name = ToString(env, key);
    const std::string text = ToString(env, value);
    bool applied = true;
    if (name == "MW2_FPS_LIMIT")
    {
        // The player's limit, which the run is held to from here on whatever
        // it sustains; MW2_FPS_AUTO leaves it to the runtime again.
        const uint32_t limit = uint32_t(std::strtoul(text.c_str(), nullptr, 10));
        frame_rate::SetLimit(limit);
        android::detail::VoteAgain();
        if (limit) adaptive::PlayerSetLimit(limit);
    }
    else if (name == "MW2_FPS_AUTO") adaptive::PlayerSetLimit(0);
    else if (name == "MW2_SHADOWS") live::SetSunShadows(text.empty() ? -1 : text != "0");
    else if (name == "MW2_DOF") live::SetDepthOfField(text != "0");
    else if (name == "MW2_FOV") applied = live::SetFieldOfView(std::strtod(text.c_str(), nullptr));
    else if (name == "MW2_LOD_BIAS") applied = live::SetDetailBias(std::strtod(text.c_str(), nullptr));
    else if (name == "MW2_TEXTURE_BUDGET_MB")
        android::perf::SetTextureBudgetMB(uint32_t(std::strtoul(text.c_str(), nullptr, 10)));
    else if (name == "MW2_SHARPEN")
        vk::sharpen::Set(uint32_t(std::strtoul(text.c_str(), nullptr, 10)));
    else applied = false;
    LOGI("android: %s=%s %s", name.c_str(), text.c_str(),
         applied ? "from now on" : "is read at the start of a run");
    return applied ? JNI_TRUE : JNI_FALSE;
}

MW2_NATIVE(void, nativeSelectDriver)(JNIEnv* env, jobject, jstring directory, jstring library)
{
    const std::string folder = ToString(env, directory);
    const std::string name = ToString(env, library);
    android::driver::Select(folder.empty() ? nullptr : folder.c_str(),
                            name.empty() ? nullptr : name.c_str());
}

// A line of the app's own in this process's log: what it knows that the
// runtime does not (the device, the game package), and why a run was not
// started, which used to be on the screen alone.
MW2_NATIVE(void, nativeLog)(JNIEnv* env, jobject, jboolean failure, jstring text)
{
    const std::string line = ToString(env, text);
    if (failure == JNI_TRUE) LOGE("app: %s", line.c_str());
    else LOGI("app: %s", line.c_str());
}

MW2_NATIVE(jstring, nativeDriverDescription)(JNIEnv* env, jobject)
{
    std::string text = android::driver::Description();
    if (android::driver::CustomDriverFailed())
        text += " (the imported driver would not load)";
    return FromString(env, text);
}

// The driver self-test (gpu/vulkan/selftest.cpp), in the process the app
// starts for it: "" when the selected driver drew the test frame right, or
// what went wrong. `report` is the file its steps are written to.
MW2_NATIVE(jstring, nativeDriverSelfTest)(JNIEnv* env, jobject, jstring report)
{
    return FromString(env, android::driver::SelfTest(ToString(env, report).c_str()));
}

// What the last frame looked at looked like (picture_probe.h): how many have
// been looked at, whether it was one colour, per thousand the samples unlike
// their neighbours, those of the ground's colour and those unlike their
// neighbours as at the look before, the brightness, the frame's draws.
MW2_NATIVE(void, nativePictureProbe)(JNIEnv* env, jobject, jintArray out)
{
    if (!out || env->GetArrayLength(out) < 7) return;
    const vk::probe::Picture picture = vk::probe::Last();
    const jint values[7] = { jint(picture.serial), picture.flat ? 1 : 0, jint(picture.isolated), jint(picture.ground),
                             jint(picture.stable), jint(picture.luma), jint(picture.draws) };
    env->SetIntArrayRegion(out, 0, 7, values);
}

// The app has seen a picture on this driver, now or in an earlier run: no
// more frames are looked at.
MW2_NATIVE(void, nativePictureSettled)(JNIEnv*, jobject)
{
    vk::probe::Settle();
}

#if MW2_SPLIT_GAME
// The recompiled code, from the package the player built it into
// (GameLibrary.kt). Before nativeStart, and once: "" when it is loaded, or
// what is wrong with it.
MW2_NATIVE(jstring, nativeLoadGame)(JNIEnv* env, jobject, jstring path)
{
    return FromString(env, game::Load(ToString(env, path).c_str()));
}
#endif

MW2_NATIVE(jboolean, nativeStart)(JNIEnv* env, jobject, jstring gameDirectory, jstring homeDirectory)
{
    if (g_started.exchange(true, std::memory_order_acq_rel))
    {
        LOGW("android: the game is already running");
        return JNI_TRUE;
    }
    g_gameFolder = ToString(env, gameDirectory);
    if (g_gameFolder.empty()) g_gameFolder = g_paths.external + "/game";

    // Saves are written relative to the current directory. The app names it
    // (Title.home): the folder the game folder is in, or one of the title's
    // own where the app carries both titles.
    std::string home = ToString(env, homeDirectory);
    if (home.empty()) home = g_gameFolder.substr(0, g_gameFolder.find_last_of('/'));
    if (!home.empty() && chdir(home.c_str()) != 0)
        LOGW("android: could not change directory to %s", home.c_str());
    install::SetGameFolder(g_gameFolder);

    crash::Step("start", "memory defaults and the game thread");
    android::perf::ApplyMemoryDefaults();
    android::detail::SetRunning(true);

    const std::string image = g_gameFolder + "/" + TitleExecutable();
    if (access(image.c_str(), R_OK) != 0)
    {
        TellTheApp("The game files are not installed.");
        g_started.store(false, std::memory_order_release);
        return JNI_FALSE;
    }
    if (!StartGameThread(image, g_gameFolder))
    {
        TellTheApp("The game thread would not start.");
        g_started.store(false, std::memory_order_release);
        return JNI_FALSE;
    }
    TellTheApp("Loading");
    return JNI_TRUE;
}

// Ending a run is the process ending. The guest never returns, its threads
// are inside recompiled code that cannot be unwound, and a driver mid-frame
// does not take kindly to its device disappearing. So: stop the audio, let
// the log out, and let the app kill the process -- which Android is perfectly
// happy with, and which cannot crash.
MW2_NATIVE(void, nativeRequestStop)(JNIEnv*, jobject)
{
    LOGI("android: the app asked the run to end");
    adaptive::Write();
    android::audio::SetMuted(true);
    android::detail::SetRunning(false);
    android::audio::Close();
}

MW2_NATIVE(jboolean, nativeIsRunning)(JNIEnv*, jobject)
{
    return g_started.load(std::memory_order_acquire) ? JNI_TRUE : JNI_FALSE;
}

MW2_NATIVE(jstring, nativeStatus)(JNIEnv* env, jobject)
{
    return FromString(env, android::Status());
}

MW2_NATIVE(jstring, nativeLogTail)(JNIEnv* env, jobject)
{
    return FromString(env, android::detail::LogTail());
}

// Why the renderer cannot show the game, or "" while nothing says it cannot
// (android::RendererFailed). The app asks twice a second from the start of a
// run and puts it in front of the player in place of the black screen.
MW2_NATIVE(jstring, nativeRendererFailure)(JNIEnv* env, jobject)
{
    std::lock_guard lock(g_failureLock);
    return FromString(env, g_failure);
}

// The performance report a player shares from the game's menu: the graphics
// device and driver, what the run is held to and how it has gone
// (adaptive::Report), and the sound's side of it. The app adds the phone and
// the settings.
MW2_NATIVE(jstring, nativePerformance)(JNIEnv* env, jobject)
{
    std::string text = "driver: " + android::driver::Description() + "\n" + adaptive::Report();
    char line[200];
    std::snprintf(line, sizeof line, "sound: %llu underruns since the start, the sink holds %u ms when the mixer"
                  " is on time (%u ms is the device's own)\n",
                  (unsigned long long)android::audio::Underruns(),
                  unsigned(android::audio::CushionFrames() * 256 * 1000 / 48000),
                  unsigned(android::audio::DeviceFrames() * 256 * 1000 / 48000));
    text += line;
    std::snprintf(line, sizeof line, "textures: %.0f MB held\n", double(vk::textures::LiveBytes()) / (1024.0 * 1024.0));
    text += line;
    return FromString(env, text);
}

// The run's play so far, for a player who chose to send performance reports
// (docs/perf-reports.md, PerfReports.kt): a line each of name=value, numbers
// and names and no path. The app asks as the run goes, since a run a player
// ends is killed, and adds the phone and the settings.
MW2_NATIVE(jstring, nativeSession)(JNIEnv* env, jobject)
{
    const adaptive::Session session = adaptive::SessionSoFar();
    static const char* const kLimits[] = { "unknown", "gpu", "cpu" };
    char numbers[160];
    std::snprintf(numbers, sizeof numbers, "seconds=%.0f\nfps=%.1f\nlow1=%.1f\nlimit=%s\n", session.seconds,
                  session.fps, session.low1, kLimits[session.limit]);
    return FromString(env, std::string(numbers) + "map=" + kernel::LevelAsked() + "\ngpu=" + vk::pipeline::DeviceName() +
                               "\ndriver=" + vk::pipeline::DriverName() + "\ndriver_version=" +
                               vk::pipeline::DriverVersion() + "\n");
}

// ---- the surface -----------------------------------------------------------

MW2_NATIVE(void, nativeSurfaceChanged)(JNIEnv* env, jobject, jobject surface, jint width,
                                       jint height, jfloat refreshHz)
{
    if (!surface)
    {
        android::detail::DestroyWindow();
        return;
    }
    ANativeWindow* window = ANativeWindow_fromSurface(env, surface);
    if (!window)
    {
        LOGW("android: the surface handed over has no native window");
        return;
    }
    android::detail::SetWindow(window, uint32_t(std::max(width, 0)), uint32_t(std::max(height, 0)),
                               double(refreshHz));
    // SetWindow took its own reference.
    ANativeWindow_release(window);
}

MW2_NATIVE(void, nativeSurfaceDestroyed)(JNIEnv*, jobject)
{
    android::detail::DestroyWindow();
}

MW2_NATIVE(void, nativeSetPaused)(JNIEnv*, jobject, jboolean paused)
{
    // Away: the title and the mixer stop at their next frame, and the
    // stream pauses. Back: the stream starts first, so the ring is cleared
    // of what was left in it before the mixer writes the frames of now.
    if (paused == JNI_TRUE)
    {
        android::detail::SetPaused(true);
        android::audio::SetMuted(true);
        android::audio::SetPaused(true);
    }
    else
    {
        android::audio::SetPaused(false);
        android::audio::SetMuted(false);
        android::detail::SetPaused(false);
    }
    // onPause comes before the surface goes, and is all a game left behind
    // another window gets: from here the system may kill it for its memory.
    if (paused == JNI_TRUE) vk::renderer::SaveCaches();
}

MW2_NATIVE(void, nativeTrimMemory)(JNIEnv*, jobject, jint level)
{
    android::perf::TrimMemory(int(level));
}

MW2_NATIVE(void, nativeRestoreMemory)(JNIEnv*, jobject)
{
    android::perf::RestoreMemory();
}

MW2_NATIVE(void, nativeSetRefreshRate)(JNIEnv*, jobject, jfloat hz)
{
    android::detail::SetRefreshHz(double(hz));
}

// ---- input -----------------------------------------------------------------

MW2_NATIVE(void, nativeTouchState)(JNIEnv*, jobject, jint buttons, jint leftTrigger,
                                   jint rightTrigger, jfloat leftX, jfloat leftY,
                                   jfloat rightX, jfloat rightY)
{
    android::input::Pad pad;
    pad.buttons = uint16_t(buttons);
    // Above the pad's sixteen bits: the overlay's Talk button
    // (NativeBridge.TALK), which is push-to-talk and no controller's button.
    android::voice::SetTalking((buttons & 0x10000) != 0);
    pad.leftTrigger = uint8_t(std::clamp(int(leftTrigger), 0, 255));
    pad.rightTrigger = uint8_t(std::clamp(int(rightTrigger), 0, 255));
    auto axis = [](float value) {
        value = std::clamp(value, -1.0f, 1.0f);
        return int16_t(value * (value < 0 ? 32768.0f : 32767.0f));
    };
    pad.leftX = axis(leftX);
    pad.leftY = axis(leftY);
    pad.rightX = axis(rightX);
    pad.rightY = axis(rightY);
    android::input::SetTouchPad(pad);
}

// The app's times are the system's uptime, which is the steady clock's.
MW2_NATIVE(void, nativeLookDelta)(JNIEnv*, jobject, jfloat dx, jfloat dy, jlong eventNanos)
{
    android::input::AddLook(float(dx), float(dy), eventNanos);
}

MW2_NATIVE(void, nativeGyroDelta)(JNIEnv*, jobject, jfloat right, jfloat down, jlong eventNanos)
{
    android::input::AddGyro(float(right), float(down), eventNanos);
}

MW2_NATIVE(void, nativeLookEnd)(JNIEnv*, jobject)
{
    android::input::ClearLook();
}

MW2_NATIVE(void, nativeLookSettings)(JNIEnv*, jobject, jfloat degreesX, jfloat degreesY,
                                     jfloat sightsFactor, jint gyroMode)
{
    android::input::SetLookSettings(degreesX, degreesY, sightsFactor, gyroMode);
}

MW2_NATIVE(void, nativePadState)(JNIEnv*, jobject, jint user, jint buttons, jint leftTrigger,
                                 jint rightTrigger, jfloat leftX, jfloat leftY, jfloat rightX,
                                 jfloat rightY)
{
    android::input::Pad pad;
    pad.buttons = uint16_t(buttons);
    pad.leftTrigger = uint8_t(std::clamp(int(leftTrigger), 0, 255));
    pad.rightTrigger = uint8_t(std::clamp(int(rightTrigger), 0, 255));
    auto axis = [](float value) {
        value = std::clamp(value, -1.0f, 1.0f);
        return int16_t(value * (value < 0 ? 32768.0f : 32767.0f));
    };
    pad.leftX = axis(leftX);
    pad.leftY = axis(leftY);
    pad.rightX = axis(rightX);
    pad.rightY = axis(rightY);
    android::input::SetHardwarePad(uint32_t(std::clamp(int(user), 0, 3)), pad);
}

MW2_NATIVE(void, nativePadConnected)(JNIEnv*, jobject, jint user, jboolean connected)
{
    android::input::SetHardwarePadConnected(uint32_t(std::clamp(int(user), 0, 3)),
                                            connected == JNI_TRUE);
}

MW2_NATIVE(void, nativePadEnabled)(JNIEnv*, jobject, jboolean enabled)
{
    android::input::SetHardwarePadEnabled(enabled == JNI_TRUE);
}

// The title's lobby "Invite friends" from the pause menu: the players this
// copy hears, a line each (id, tab, name), and the invitation of the one
// the player taps. Nobody is invited unasked: through a relay the others
// are strangers.
MW2_NATIVE(jstring, nativeInvitable)(JNIEnv* env, jobject)
{
    std::string lines;
    online::FriendList list;
    if (auto* service = online::Started(); service && service->Friends(list))
    {
        char id[20];
        for (const online::Friend& one : list.playing)
        {
            std::snprintf(id, sizeof id, "%llx\t", static_cast<unsigned long long>(one.id));
            lines += id + one.name + "\n";
        }
    }
    return FromString(env, lines);
}

MW2_NATIVE(jboolean, nativeInvitePlayer)(JNIEnv*, jobject, jlong id)
{
    if (auto* service = online::Started()) return service->InviteFriend(uint64_t(id)) ? JNI_TRUE : JNI_FALSE;
    return JNI_FALSE;
}

// How many other copies this one hears, for the HUD's network line.
MW2_NATIVE(jint, nativeLanPeers)(JNIEnv*, jobject)
{
    if (auto* service = online::Started()) return jint(service->PeerCount());
    return 0;
}

// Joinable peers for the join picker, a line each: id, tab, name.
MW2_NATIVE(jstring, nativeLanJoinable)(JNIEnv* env, jobject)
{
    std::string peers;
    if (auto* service = online::Started()) peers = service->JoinablePeers();
    return FromString(env, peers);
}

// Join a heard peer right now (an explicit tap: no accept flag needed).
MW2_NATIVE(jboolean, nativeLanJoinPeer)(JNIEnv*, jobject, jlong id)
{
    if (auto* service = online::Started()) return service->JoinPeer(uint64_t(id)) ? JNI_TRUE : JNI_FALSE;
    return JNI_FALSE;
}

// ---- installing ------------------------------------------------------------

MW2_NATIVE(jboolean, nativeGameInstalled)(JNIEnv* env, jobject, jstring gameDirectory)
{
    const std::string folder = ToString(env, gameDirectory);
    if (folder.empty()) return JNI_FALSE;
    install::SetGameFolder(folder);
    return install::Installed() ? JNI_TRUE : JNI_FALSE;
}

// Blocking: the app calls it from a thread of its own and polls the progress.
// Returns null when it worked, or the sentence to show when it did not.
// `link`: for a game played from the disc image, which copies the
// executables alone.
MW2_NATIVE(jstring, nativeInstall)(JNIEnv* env, jobject, jstring source, jstring gameDirectory, jboolean link)
{
    const std::string from = ToString(env, source);
    const std::string folder = ToString(env, gameDirectory);
    if (from.empty() || folder.empty()) return FromString(env, "Nothing to install from.");

    install::SetGameFolder(folder);
    {
        std::lock_guard lock(g_progressLock);
        g_progressFile.clear();
        g_progressDone = g_progressTotal = 0;
    }
    std::string error;
    const bool ok = install::InstallFrom(from, error, InstallReport, nullptr, link == JNI_TRUE);
    if (ok) return nullptr;
    return FromString(env, error);
}

// Blocking, as nativeInstall: Advanced Warfare's install disc's language
// folders that the game folder has not yet, alone (Settings, Voice language).
MW2_NATIVE(jstring, nativeInstallLanguages)(JNIEnv* env, jobject, jstring source, jstring gameDirectory)
{
    const std::string from = ToString(env, source);
    const std::string folder = ToString(env, gameDirectory);
    if (from.empty() || folder.empty()) return FromString(env, "Nothing to install from.");

    install::SetGameFolder(folder);
    {
        std::lock_guard lock(g_progressLock);
        g_progressFile.clear();
        g_progressDone = g_progressTotal = 0;
    }
    std::string error;
    if (install::InstallLanguagesFrom(from, error, InstallReport, nullptr)) return nullptr;
    return FromString(env, error);
}

// The size of the game folder's copies of the disc image's files, which a
// game played from the image does not need; removed when asked.
MW2_NATIVE(jlong, nativeCopiedFiles)(JNIEnv* env, jobject, jstring source, jstring gameDirectory, jboolean remove)
{
    const std::string from = ToString(env, source);
    const std::string folder = ToString(env, gameDirectory);
    if (from.empty() || folder.empty()) return 0;
    install::SetGameFolder(folder);
    return jlong(install::CopiedFiles(from, remove == JNI_TRUE));
}

MW2_NATIVE(jstring, nativeInstallProgress)(JNIEnv* env, jobject, jlongArray out)
{
    std::lock_guard lock(g_progressLock);
    if (out && env->GetArrayLength(out) >= 2)
    {
        jlong values[2] = { jlong(g_progressDone), jlong(g_progressTotal) };
        env->SetLongArrayRegion(out, 0, 2, values);
    }
    return FromString(env, g_progressFile);
}

MW2_NATIVE(void, nativeCancelInstall)(JNIEnv*, jobject)
{
    install::CancelInstall();
}

// Blocking: applies the downloaded title update 6 after the disc install
// (TU6 builds). Returns null when it worked, else the sentence to show.
MW2_NATIVE(jstring, nativeApplyTu6)(JNIEnv* env, jobject, jstring packagePath, jstring gameDirectory)
{
    const std::string package = ToString(env, packagePath);
    const std::string folder = ToString(env, gameDirectory);
    if (package.empty() || folder.empty()) return FromString(env, "The update has nowhere to go.");
    install::SetGameFolder(folder);
    std::string error;
    if (install::ApplyTu6(package, error)) return nullptr;
    if (error.empty()) error = "The update could not be applied.";
    return FromString(env, error);
}

// Blocking: writes an executable a title update makes (Advanced Warfare's
// updated multiplayer, Black Ops III's two) for the build of its game code on
// the device. Returns null when it worked, else the sentence to show; other
// games' apps have no such executable.
MW2_NATIVE(jstring, nativeMakeUpdatedExecutable)(JNIEnv* env, jobject, jstring packagePath, jstring discExecutable, jstring target)
{
    std::string error = "This game has no title update to build.";
#if (defined(AW_TITLE) || defined(BO3_TITLE)) && defined(MW2_HAVE_XEX_PATCHER)
    if (install::MakeUpdatedExecutable(ToString(env, packagePath), ToString(env, discExecutable), ToString(env, target), error))
        return nullptr;
#else
    (void)packagePath; (void)discExecutable; (void)target;
#endif
    return FromString(env, error);
}

// ---- what the overlay shows -------------------------------------------------

MW2_NATIVE(void, nativeStats)(JNIEnv* env, jobject, jfloatArray out)
{
    if (!out) return;
    const jsize len = env->GetArrayLength(out);
    if (len < 4) return;

    const uint64_t presented = vk::PresentedFrames();
    const auto now = std::chrono::steady_clock::now();
    {
        std::lock_guard lock(g_statsLock);
        if (g_lastStatsAt.time_since_epoch().count() == 0)
        {
            g_lastStatsAt = now;
            g_lastPresented = presented;
        }
        const double seconds = std::chrono::duration<double>(now - g_lastStatsAt).count();
        if (seconds >= 0.25)
        {
            const uint64_t frames = presented - g_lastPresented;
            const float measured = float(double(frames) / seconds);
            // A little smoothing: the number is for a player watching it, not
            // for a measurement.
            g_fps = g_fps > 0 ? g_fps * 0.6f + measured * 0.4f : measured;
            g_lastPresented = presented;
            g_lastStatsAt = now;
        }
    }

    uint32_t width = 0, height = 0;
    android::WindowSize(width, height);
    std::vector<jfloat> values(len, 0.0f);
    values[0] = jfloat(g_fps);
    values[1] = jfloat(double(vk::textures::LiveBytes()) / (1024.0 * 1024.0));
    values[2] = jfloat(width);
    values[3] = jfloat(height);
    if (len >= 5)
    {
        values[4] = g_fps > 0.01f ? jfloat(1000.0f / g_fps) : 0.0f;
    }
    if (len >= 6)
    {
        values[5] = jfloat(presented);
    }
    if (len >= 7)
    {
        auto ws = vk::renderer::detail::GetWarmupStats();
        values[6] = jfloat(ws.queued);
        if (len >= 8) values[7] = jfloat(ws.completed);
        if (len >= 9) values[8] = jfloat(ws.lastCompileMs);
        // The compile before the first frame, shown over the black screen.
        if (len >= 22)
        {
            values[19] = jfloat(ws.bootTotal);
            values[20] = jfloat(ws.bootDone);
            values[21] = ws.bootKept ? 1.0f : 0.0f;
        }
    }
    if (len >= 14)
    {
        // What the run is held to and what the last two seconds of play took
        // (adaptive.h), and the rate the app asks the display for a mode of:
        // the one held to, or the display's fastest.
        const adaptive::Now now = adaptive::Current();
        values[9] = jfloat(now.target);
        values[10] = jfloat(now.gpuMs);
        values[11] = jfloat(now.scenePercent);
        values[12] = now.follows ? 1.0f : 0.0f;
        values[13] = jfloat(now.display);
        if (len >= 19)
        {
            // The counter's last word and the Best looking preset's measure:
            // what the last window's frames waited for (adaptive::Late, as
            // its number) and how long ago it ended, and of the play so far
            // its seconds, the chip's time a frame and the share that came late.
            values[14] = jfloat(int(now.late));
            values[15] = jfloat(now.age);
            values[16] = jfloat(now.playSeconds);
            values[17] = jfloat(now.playGpuMs);
            values[18] = jfloat(now.playMissed);
        }
    }
    env->SetFloatArrayRegion(out, 0, len, values.data());
}

MW2_NATIVE(jstring, nativeRendererInfo)(JNIEnv* env, jobject)
{
    std::string info;
    const char* dev = vk::pipeline::DeviceName();
    info += (dev && dev[0]) ? dev : "Vulkan Device";
    info += "|";
    info += vk::pipeline::LegacyMode() ? "Legacy RenderPass (VK 1.1)" : "Dynamic Rendering (VK 1.3)";
    info += "|";
    info += vk::pipeline::TextureCompressionBC() ? "Hardware BC" : "CPU Decompress (Mali Fallback)";
    return FromString(env, info);
}

MW2_NATIVE(void, nativeRunConsoleCommand)(JNIEnv* env, jobject, jstring command)
{
    const std::string text = ToString(env, command);
    if (!text.empty())
    {
        console::RunNow(text.c_str());
    }
}

// ---- the layer's own state ---------------------------------------------------

namespace
{
    android::Paths g_storedPaths;
    android::Stats g_stats;
    std::mutex g_pathLock;
}

void android::SetPaths(const Paths& paths)
{
    std::lock_guard lock(g_pathLock);
    g_storedPaths = paths;
}

const android::Paths& android::GetPaths()
{
    // No lock: the app sets these once, before anything else runs, and every
    // reader is later than that.
    return g_storedPaths;
}

bool android::Started() { return g_started.load(std::memory_order_acquire); }

void android::StartTitle(const std::string& xex, const std::string& launchData)
{
    if (!g_listener || !g_onNextTitle) return;
    JNIEnv* env = Env();
    if (!env) return;
    jstring name = FromString(env, xex);
    jstring data = FromString(env, launchData);
    env->CallVoidMethod(g_listener, g_onNextTitle, name, data);
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(name);
    env->DeleteLocalRef(data);
}

void android::Notice(const std::string& text)
{
    if (!g_listener || !g_onNotice) return;
    JNIEnv* env = Env();
    if (!env) return;
    jstring said = FromString(env, text);
    env->CallVoidMethod(g_listener, g_onNotice, said);
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(said);
}

void android::RendererFailed(const std::string& what)
{
    LOGE("renderer: nothing will be shown: %s", what.c_str());
    SetStatus(what.c_str());
    std::lock_guard lock(g_failureLock);
    if (g_failure.empty()) g_failure = what;
}

void android::PublishStats(const Stats& stats)
{
    std::lock_guard lock(g_statsLock);
    g_stats = stats;
}

android::Stats android::GetStats()
{
    std::lock_guard lock(g_statsLock);
    return g_stats;
}

#endif  // MW2_ANDROID
