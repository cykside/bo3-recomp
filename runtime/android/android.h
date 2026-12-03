#pragma once
// The Android layer: everything the runtime needs from an Android application
// that the desktop build gets from SDL, the shell and the window system.
//
// The app (android/) owns the activity, the surface and the on-screen
// controls; this header is the seam between them. Nothing here exists in a
// desktop build -- the whole layer is behind MW2_ANDROID -- and nothing in it
// calls into the guest.
//
//   window.cpp   the surface handed over by SurfaceHolder, and its lifetime
//   input.cpp    the pad the touch controls and a physical pad both feed
//   audio.cpp    the AAudio sink the mixer writes into
//   voice.cpp    the AAudio microphone voice chat reads
//   driver.cpp   which Vulkan the process uses: the system's, or a Turnip
//                driver the player imported as a zip
//   perf.cpp     core affinity, thread priority and what to drop when the
//                system asks for memory back
//   jni.cpp      the calls the app makes, and the game thread
//   log.cpp      the log, to logcat and to a file
#include <cstdint>
#include <string>

#ifdef MW2_ANDROID

struct ANativeWindow;

namespace android
{
    // ---- paths ------------------------------------------------------------
    // Set once by the app at start-up. Every one is absolute and exists.
    struct Paths
    {
        std::string files;        // internal, private: saves, caches, drivers
        std::string external;     // /sdcard/Android/data/<pkg>/files: the game
        std::string cache;        // internal cache: scratch files
        std::string nativeLib;    // the apk's lib/arm64-v8a, for the driver loader
    };
    const Paths& GetPaths();
    void SetPaths(const Paths& paths);

    // ---- the window -------------------------------------------------------
    // The surface comes and goes with the activity: it is destroyed when the
    // player leaves the game and made again when they come back, while the
    // guest keeps running. The presenter follows it through these.
    //
    // A generation counter rather than a callback: the presenter is a loop,
    // and a surface that changed twice while it was busy is still one change.
    uint64_t WindowGeneration();
    // The window to present to, with a reference taken for the caller, or
    // null when there is none. Release it with ReleaseWindow.
    ANativeWindow* AcquireWindow();
    void ReleaseWindow(ANativeWindow* window);
    // Blocks until there is a window or `milliseconds` have passed. Returns
    // whether there is one. A negative timeout waits until the run ends.
    bool WaitForWindow(int milliseconds);
    // The surface's size in pixels, as the app last reported it.
    void WindowSize(uint32_t& width, uint32_t& height);
    // What the display runs at, from the app (Display.getRefreshRate): at the
    // surface's making, and whenever the display's mode changes after it.
    double RefreshHz();
    // The activity is not in front: nothing is presented, the sound stream
    // is paused, and the title is held (WaitWhilePaused).
    bool Paused();
    // Other players are in this game (kernel::OthersHeard): a pause does
    // not hold it, so their match goes on.
    bool OnlineWithOthers();
    // Blocks while the activity is not in front, until it is again or the
    // run ends; true when it waited. The title's frame loop is held here once
    // a frame (VdSwap), the mixer once a mixer frame, and every thread of the
    // title's that runs out a wait's time, sleeps or yields
    // (kernel::HoldWhileAway), so the run then uses no processor
    // (runtime/pause_gate.h). With other players in the game it returns at
    // once, unless `evenOnline` (the mixer: nobody hears it): the frame loop
    // is then only slowed (PaceWhileAway).
    bool WaitWhilePaused(bool evenOnline = false);
    // Not in front and not held (OnlineWithOthers): the frame loop's frames
    // are kept ten a second apart, as nobody sees them.
    void PaceWhileAway();

    // The presenter acknowledges that it has let go of the window, which is
    // what surfaceDestroyed waits for before it returns to Android.
    void WindowReleased();

    // ---- the display's blanks (blank.cpp) ----------------------------------
    namespace blank
    {
        // Starts counting the blanks the system's Choreographer announces.
        // False where there is no Choreographer to ask.
        bool Start();
        // Waits until more than `count` have been announced, or for
        // `timeoutNs`: an app that is not in front is announced none.
        // Returns how many have been by then.
        uint64_t WaitPast(uint64_t count, int64_t timeoutNs);
    }

    // ---- the run ----------------------------------------------------------
    // False once the app has asked the run to end.
    bool Running();
    // Whether this process is running under the Android app at all. Only
    // false in a unit test that links the layer without starting it.
    bool Started();
    // The title asked for its other executable (XamLoaderLaunchTitle): the
    // app is told, with the launch data the title left as hexadecimal, and
    // starts the run again with that executable's library once this process
    // has gone. Returns when the app has taken the request.
    void StartTitle(const std::string& xex, const std::string& launchData);

    // What the app should show when something went wrong before the first
    // frame ("no Vulkan device", "the game files are missing", ...).
    void SetStatus(const char* text);
    std::string Status();
    // A sentence the player is to read during the run, which the app shows
    // over the game for a few seconds: a mode that cannot go online (signin.h).
    void Notice(const std::string& text);
    // The renderer cannot show the game -- no driver opened, the device
    // lacks something the renderer needs, no swapchain: the status above,
    // and the app is told at once (GameActivity.onRendererFailed), which
    // says so over the black screen with what to try and the log to share.
    void RendererFailed(const std::string& what);

    // ---- logging ----------------------------------------------------------
    // Called by log.h. `level` is 'i', 'w', 'E' or 'k'.
    void LogLine(char level, const char* text);
    void OpenLogFile(const char* path);

    // Replaces stdout and stderr with a pipe read back into the log. What
    // the runtime prints rather than logs -- the crash handler's backtrace
    // above all -- would otherwise go to /dev/null on a phone.
    void CaptureStandardStreams();
    // Waits, briefly, for what was printed to reach the log: for a thread
    // that has written a fault's report and is about to end the process.
    void SettleStandardStreams();

    // ---- what the frame-rate counter shows --------------------------------
    struct Stats
    {
        float fps = 0;              // frames the window showed, last second
        float frameMs = 0;          // the longest frame in that second
        uint32_t widthPixels = 0;
        uint32_t heightPixels = 0;
        uint64_t textureBytes = 0;
        uint64_t hostMemoryBytes = 0;
    };
    void PublishStats(const Stats& stats);
    Stats GetStats();
}

// ---- input ---------------------------------------------------------------
namespace android::input
{
    // XINPUT_GAMEPAD's button bits, as kernel/input.cpp uses them.
    inline constexpr uint16_t kDpadUp = 0x0001, kDpadDown = 0x0002, kDpadLeft = 0x0004,
        kDpadRight = 0x0008, kStart = 0x0010, kBack = 0x0020, kLeftThumb = 0x0040,
        kRightThumb = 0x0080, kLeftShoulder = 0x0100, kRightShoulder = 0x0200,
        kA = 0x1000, kB = 0x2000, kX = 0x4000, kY = 0x8000;

    struct Pad
    {
        uint16_t buttons = 0;
        uint8_t leftTrigger = 0, rightTrigger = 0;
        int16_t leftX = 0, leftY = 0, rightX = 0, rightY = 0;
    };

    // From the touch controls: an absolute state, recomputed by the overlay
    // on every touch event, so a lost event cannot leave a button held.
    void SetTouchPad(const Pad& pad);
    // The look area's movement since the last call, in the view's pixels,
    // and the gyroscope's turn in degrees to the right and downwards (when
    // the player has it on, and while aiming if that is the setting). `when`
    // is when it was made, on the steady clock in nanoseconds.
    void AddLook(float dx, float dy, long long when);
    void AddGyro(float right, float down, long long when);
    // The finger left the look area: nothing is turned after it.
    void ClearLook();
    // Degrees a pixel sideways and up and down, the share of them while the
    // left trigger is held, and the gyroscope: 0 off, 1 always, 2 while
    // aiming. Which way each axis turns is the app's (LookInvert.kt): the
    // degrees come here already signed.
    void SetLookSettings(float degreesX, float degreesY, float sightsFactor, int gyroMode);

    // From a physical pad. `user` is 0..3, as the console numbers them.
    void SetHardwarePad(uint32_t user, const Pad& pad);
    void SetHardwarePadConnected(uint32_t user, bool connected);
    // The player can switch physical pads off entirely (a pad left plugged in
    // drifting on its sticks makes the menus unusable).
    void SetHardwarePadEnabled(bool enabled);
    bool HardwarePadEnabled();

    // What XamInputGetState answers with: the touch controls and the pad
    // merged for user 0, the pad alone for the others. False when nothing is
    // connected for that user.
    bool Poll(uint32_t user, Pad& out);
    // Whether anything at all can drive that user.
    bool Connected(uint32_t user);

    // XamInputSetState's motors, passed to the app (the phone's vibrator, or
    // a pad that has its own).
    void Rumble(uint32_t user, uint16_t low, uint16_t high);
}

// ---- audio ---------------------------------------------------------------
// An AAudio stream fed by the mixer in apu/audio.cpp: 5.1 float at 48 kHz,
// downmixed to what the device takes.
namespace android::audio
{
    bool Open();
    void Close();
    // `frames` is samples per channel; the buffer is interleaved 5.1 float.
    void Write(const float* samples, uint32_t frames);
    // How much the sink still holds, in 256-sample frames, so the mixer can
    // pace itself the way it does against SDL.
    uint32_t QueuedFrames();
    // What the sink holds when the mixer is on time, in the same frames:
    // what the device takes at once and a frame more (DeviceFrames), and
    // as much again as the mixer has been late lately (MixedLate).
    uint32_t CushionFrames();
    uint32_t DeviceFrames();
    // The mixer finished a frame this long after it was due (its thread).
    void MixedLate(int64_t nanoseconds);
    bool IsOpen();
    void SetMuted(bool muted);
    // The app went to the background (true) or came back: the stream is
    // paused, not closed, and what it held from before is not played after.
    void SetPaused(bool paused);
    // How long a sample written now waits before the speaker has it, from
    // the stream's own account of what it has played: the ring's share and
    // the device's, in milliseconds. False while the stream has no account
    // yet (its first tenths of a second) or is being reopened.
    bool Latency(double& ringMs, double& deviceMs);
    // Callbacks the ring could not fill, since the start.
    uint64_t Underruns();
}

// ---- the microphone -------------------------------------------------------
// An AAudio input stream for voice chat (kernel/voice.cpp): 16 kHz mono
// 16-bit, with the phone's echo canceller where it has one. The app asks for
// the permission; without it Open fails or the samples are silence.
namespace android::voice
{
    bool Open();
    void Close();
    // Samples waiting, and taking up to `samples` of them; Read returns how
    // many it had.
    uint32_t Available();
    uint32_t Read(int16_t* out, uint32_t samples);
    // The on-screen push-to-talk button, held or not.
    void SetTalking(bool talking);
    bool Talking();
}

// ---- the Vulkan driver ----------------------------------------------------
namespace android::driver
{
    // The driver the player chose, or nothing for the system's.
    // `directory` holds the unpacked zip (meta.json and the library).
    void Select(const char* directory, const char* libraryName);

    // Opens the Vulkan implementation and returns vkGetInstanceProcAddr, or
    // null with `error` filled in. Tried in order: the chosen driver through
    // libadrenotools if this build has it, the chosen driver on its own, then
    // the system's libvulkan.so.
    void* Open(std::string& error);
    // What was opened, for the log and the app's "driver" line.
    const std::string& Description();
    // True when the chosen driver was asked for and did not load, so the app
    // can tell the player instead of silently running on the system's.
    bool CustomDriverFailed();
    // Whether the selected driver can run the renderer (gpu/vulkan/selftest.cpp):
    // the device made as a run makes it and one frame drawn off screen and
    // read back. "" when every pixel checked is right, or what went wrong;
    // each step is written to `reportPath` as it starts. For a process of its
    // own, which a driver that crashes takes with it.
    std::string SelfTest(const char* reportPath);
}

// ---- performance ----------------------------------------------------------
namespace android::perf
{
    // The cores that clock highest, so the guest's main thread and the
    // renderer do not land on the little cluster mid-firefight.
    void PinToBigCores();
    void PinToAllCores();
    // A thread that must not be late: the guest's main thread. `tid` 0 is
    // the calling thread.
    void RaiseThreadPriority(int tid = 0);
    // The audio mixer's thread and the title's threads that drive the
    // decoder or feed XAudio2 (Bink's sound thread), above that one: what
    // they do is short, and late it is heard.
    void RaiseAudioPriority(int tid = 0);
    // The scheduler's utilization clamp (uClamp) on the calling thread, as
    // sched_setattr asks it: MW2_UCLAMP opts in, MW2_UCLAMP_MIN/MAX set the
    // bounds in percent. Where the kernel has no task uclamp the syscall
    // fails and the run is unchanged.
    void ApplyUclamp();
    // How much RAM the device has, in MB, and how much is free right now.
    uint32_t TotalMemoryMB();
    uint32_t AvailableMemoryMB();
    // ComponentCallbacks2.onTrimMemory: release what can be released.
    void TrimMemory(int level);
    // The other half of it, when the run comes back.
    void RestoreMemory();
    // MW2_TEXTURE_BUDGET_MB under a running title (the app's in-game menu):
    // the texture cache's budget from now on, or with 0 the one this device
    // is given unasked.
    void SetTextureBudgetMB(uint32_t megabytes);
    // Sets the defaults the renderer reads out of the environment, sized for
    // this device, before anything reads them. Never overrides a value the
    // app set itself.
    void ApplyMemoryDefaults();
    // The instant-boot shader budget, sized for this device: how many
    // recorded pipelines PrewarmFromCache compiles synchronously, and the
    // deadline for them. Bigger phones compile more up front and warm sooner.
    void PrewarmBudget(uint32_t& maxSync, uint32_t& deadlineMs);
    // The Adreno the kernel's driver names ("Adreno650v3"), or "" where
    // there is none. Known before Vulkan is, which is when the driver's own
    // settings have to be made.
    const char* AdrenoModel();
    // Whether it is of the 6xx class: Turnip's image compression resets
    // that class (driver.cpp), and its scene starts smaller in the two
    // titles that take another size (render_size.cpp). Everything else a
    // device is given follows what it is measured to sustain (adaptive.h).
    bool Adreno6xx();
    // Whether it is of the 6xx gen1 class (Adreno 615/616/618/619: the
    // Snapdragon 710/712/720G/730/732G of 2019-21, a quarter of a Snapdragon
    // 865's graphics chip). Their adaptive run starts at 60 rather than the
    // screen's rate (FrameRates.steps), their shader prewarm is the
    // conservative tier (PrewarmBudget), and their scene can step further
    // down than the rest of the 6xx (renderer_scene.cpp).
    bool Adreno6xxGen1();
    // The shader cores of the Mali the kernel's driver names ("Mali-G57 1
    // cores r0p1 0x9091" in its gpuinfo), or 0 where there is no Mali or
    // the kernel does not say. Known before Vulkan is, as the Adreno's
    // model: the title is told its sizes by it (render_size.cpp).
    uint32_t MaliCores();
    // The Adreno's clock now as a share of its fastest (587 of 670 MHz is
    // 0.88): its governor lowers the clock while the chip has time in hand,
    // so a frame's time on the chip is that much longer than it need be.
    // 1 where the kernel does not say.
    double AdrenoClockShare();
}

#endif  // MW2_ANDROID
