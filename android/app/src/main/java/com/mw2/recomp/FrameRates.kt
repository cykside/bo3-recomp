package com.mw2.recomp

import java.io.File
import kotlin.math.roundToInt

/**
 * The frame-rate caps a screen is offered and the rates a run that follows
 * the device may be held to (Prefs.fpsLimits, Prefs.fpsSteps), without the
 * Android objects they are read from, so that they can be checked
 * (FrameRatesTest).
 *
 * A small graphics chip (MW2_SMALL_GPU: a Mali of one or two shader cores)
 * is offered 20 and 25 as well, as a choice and not a default. On a K56
 * (Mali-G57, one core, 60 Hz) The Bog under 30 ran at 28 frames a second
 * with 165 late in 95 s, under 20 (D3D's interval of three, each frame on
 * screen for three blanks) at 20.2 with 19 late, under 25 (the title's
 * limiter) at 25.6 with 34; Modern Warfare 3 and 2 ran at 25.1 and 22.1
 * under 25 against 23.6 and 20.3 under 30, but under 20 at 15.9 and 14.1,
 * a frame missing its third blank for a fourth. So Auto does not go under
 * 30 on such a chip: held to 20 by it, all three titles ran at 14 to 20.
 */
object FrameRates {

    /** The caps offered on every screen that has a mode that fast. */
    val LIMITS = listOf(30, 60, 90, 120)

    /** The caps a small chip is offered as well. */
    val SMALL_LIMITS = listOf(20, 25)

    /** The slowest cap there is: what a saved one is held to. */
    val LEAST = SMALL_LIMITS.first()

    /**
     * The fastest cap the screen can show: the highest of [LIMITS] at or
     * under its fastest mode, 3% under counted as the runtime's pacing
     * matches a mode (118.4 Hz is 120).
     */
    fun fastest(modes: List<Float>): Int {
        val top = modes.maxOrNull() ?: 60f
        return LIMITS.filter { it <= top * 1.03f }.maxOrNull() ?: 60
    }

    /**
     * The caps offered, slowest first: [LIMITS] up to the screen's
     * [fastest], on a small chip [SMALL_LIMITS], and the one saved (`saved`,
     * 0 for none) whatever it is.
     */
    fun limits(modes: List<Float>, small: Boolean, saved: Int): List<Int> {
        val top = fastest(modes)
        val slow = if (small) SMALL_LIMITS else emptyList()
        return (slow + LIMITS.filter { it <= top } + listOf(saved).filter { it > 0 }).distinct().sorted()
    }

    /**
     * The rates a run that follows the device may be held to, fastest first
     * (MW2_FPS_STEPS): the cap it starts at, and under it every rate the
     * screen has a mode for and the half of each, down to 30. Each is one
     * the screen shows evenly.
     */
    fun steps(modes: List<Float>): List<Int> {
        val top = fastest(modes)
        val rates = modes.map { it.roundToInt() }
        return (rates + rates.map { it / 2 } + top).filter { it in LIMITS.first()..top }.distinct().sortedDescending()
    }

    /**
     * The shader cores of the Mali a kernel driver's gpuinfo names ("Mali-G57
     * 1 cores r0p1 0x9091"), or 0 where it names no Mali or no count: the
     * rule of runtime/android/perf.cpp's MaliCores.
     */
    fun maliCores(gpuinfo: String?): Int {
        val line = gpuinfo?.lineSequence()?.firstOrNull() ?: return 0
        if (!line.startsWith("Mali")) return 0
        return Regex("""(\d+) cores""").find(line)?.groupValues?.get(1)?.toIntOrNull() ?: 0
    }

    /** A Mali of one or two shader cores by the kernel's count: what MW2_SMALL_GPU is unset (runtime/render_size.cpp). */
    val smallChip: Boolean by lazy {
        val text = runCatching { File("/sys/class/misc/mali0/device/gpuinfo").readText() }.getOrNull()
        maliCores(text) in 1..2
    }
}
