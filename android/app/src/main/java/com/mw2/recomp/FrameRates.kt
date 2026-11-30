package com.mw2.recomp

import java.io.File
import kotlin.math.abs
import kotlin.math.roundToInt

/**
 * The frame-rate caps a screen is offered and the rates a run that follows
 * the device may be held to (Prefs.fpsLimits, Prefs.fpsSteps), without the
 * Android objects they are read from, so that they can be checked
 * (FrameRatesTest).
 *
 * A small graphics chip (MW2_SMALL_GPU: a Mali of one or two shader cores)
 * is offered caps under 30 as well. A K56 (Mali-G57, one core) drew Call of
 * Duty 4's The Bog at 29.3 frames a second under 30, and showed them at two
 * blanks and three by turns; under 20, D3D's interval of three
 * (runtime/frame_rate.h), each frame stayed for three blanks. A cap is
 * offered only where the screen shows it evenly, a whole number of blanks a
 * frame: 25 on a 50 or 100 Hz mode, not on a 60 Hz one, where its frames
 * would stay for two blanks and three by turns as 29 under 30 do.
 */
object FrameRates {

    /** The caps offered on every screen that has a mode that fast. */
    val LIMITS = listOf(30, 60, 90, 120)

    /** The caps a small chip is offered as well, where the screen shows them evenly. */
    val SMALL_LIMITS = listOf(20, 25)

    /** The slowest cap there is: what a saved one is held to. */
    val LEAST = SMALL_LIMITS.first()

    /** Whether a mode of the screen shows `limit` frames a second for a whole number of its blanks each (3% off, as DisplayRate). */
    fun even(limit: Int, modes: List<Float>): Boolean = modes.any {
        val blanks = it / limit
        blanks >= 0.97f && abs(blanks - blanks.roundToInt()) < 0.03f
    }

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
     * [fastest], on a small chip those of [SMALL_LIMITS] the screen shows
     * evenly, and the one saved (`saved`, 0 for none) whatever it is.
     */
    fun limits(modes: List<Float>, small: Boolean, saved: Int): List<Int> {
        val top = fastest(modes)
        val slow = if (small) SMALL_LIMITS.filter { even(it, modes) } else emptyList()
        return (slow + LIMITS.filter { it <= top } + listOf(saved).filter { it > 0 }).distinct().sorted()
    }

    /**
     * The rates a run that follows the device may be held to, fastest first
     * (MW2_FPS_STEPS): the cap it starts at, and under it every rate the
     * screen has a mode for and the half of each, down to 30; on a small
     * chip the third of each as well, down to 20. Each is one the screen
     * shows evenly.
     */
    fun steps(modes: List<Float>, small: Boolean): List<Int> {
        val top = fastest(modes)
        val rates = modes.map { it.roundToInt() }
        val thirds = if (small) rates.map { it / 3 } else emptyList()
        val least = if (small) LEAST else LIMITS.first()
        return (rates + rates.map { it / 2 } + thirds + top).filter { it in least..top }.distinct().sortedDescending()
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
