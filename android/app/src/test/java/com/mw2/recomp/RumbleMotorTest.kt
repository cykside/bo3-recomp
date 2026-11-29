package com.mw2.recomp

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * RumbleMotor against what a title sends: one M4 shot in Call of Duty 4's The
 * Bog as traced on Windows (MW2_RUMBLE_TRACE, 60 frames a second: the faster
 * motor's speed by milliseconds from the shot), played back as the activity
 * plays it, with a vibrator that runs each vibration for its length unless
 * replaced or cancelled.
 */
class RumbleMotorTest {
    private val shot = listOf(
        0L to 0xFFFF, 19L to 0xFFFF, 34L to 0xFFFF, 50L to 0xFFFF, 67L to 0xFFFF, 84L to 0xFFFF,
        99L to 0xA485, 117L to 0x4C36, 134L to 0x46C8, 150L to 0x4191, 168L to 0x3D3D, 184L to 0x392A,
        200L to 0x34D6, 217L to 0x3082, 233L to 0x2C6F, 251L to 0x287F, 267L to 0x24AB, 284L to 0x2111,
        301L to 0x1D3D, 318L to 0x1969, 335L to 0x15CF, 352L to 0x12CF, 368L to 0x0FFB, 385L to 0x0D52,
        402L to 0x0A7E, 417L to 0x07C0, 434L to 0x0641, 451L to 0x04AB, 468L to 0x0314, 484L to 0x0196,
        501L to 0x0000,
    )

    /** What the vibrator was asked, and what it was doing at each millisecond. */
    private class Run(val starts: List<Pair<Long, Int>>, val cancels: List<Long>, val running: IntArray)

    // The activity's loop: each speed through set() and poll(), and poll()
    // again at nextAt(), as its handler would; the vibrator as a timeline.
    private fun play(speeds: List<Pair<Long, Int>>, until: Long): Run {
        val motor = RumbleMotor()
        val starts = mutableListOf<Pair<Long, Int>>()
        val cancels = mutableListOf<Long>()
        val running = IntArray(until.toInt() + 1)
        var next = 0
        var tick = RumbleMotor.NOT_YET
        for (now in 0L..until) {
            var acted = false
            while (next < speeds.size && speeds[next].first == now) {
                motor.set(now, speeds[next].second)
                next++
                acted = true
            }
            if (acted || now >= tick) {
                when (val action = motor.poll(now)) {
                    RumbleMotor.CANCEL -> cancels += now
                    RumbleMotor.NOTHING -> {}
                    else -> starts += now to action
                }
                tick = motor.nextAt()
            }
        }
        // The vibrator: the last request before each millisecond decides it.
        for (now in 0..until.toInt()) {
            val start = starts.lastOrNull { it.first <= now }
            val cancel = cancels.lastOrNull { it <= now }
            running[now] = when {
                start == null -> 0
                cancel != null && cancel >= start.first -> 0
                now - start.first >= RumbleMotor.ONE_SHOT_MILLIS -> 0
                else -> start.second
            }
        }
        return Run(starts, cancels, running)
    }

    private fun targetAt(speeds: List<Pair<Long, Int>>, now: Long): Int =
        RumbleMotor.amplitudeOf(speeds.lastOrNull { it.first <= now }?.second ?: 0)

    @Test
    fun aShotStartsAtOnceAtFullStrengthAndStopsWhenTheTitleDoes() {
        val run = play(shot, 700)
        assertEquals(0L to 255, run.starts.first())
        assertEquals(listOf(501L), run.cancels)
        for (now in 501..700) assertEquals("still running at $now ms", 0, run.running[now])
    }

    @Test
    fun aFallingCurveIsAFewVibrationsNotOneAFrame() {
        val run = play(shot, 700)
        // The first frame and the 25 amplitude changes after it (the last a
        // cancel) were 26 requests of their own before.
        val changes = shot.zipWithNext().count { (a, b) -> RumbleMotor.amplitudeOf(a.second) != RumbleMotor.amplitudeOf(b.second) }
        assertEquals(25, changes)
        assertTrue("${run.starts.size} vibrations", run.starts.size <= 501 / RumbleMotor.STEP_MILLIS.toInt() + 1)
        for ((a, b) in run.starts.zipWithNext()) assertTrue("$a then $b", b.first - a.first >= RumbleMotor.STEP_MILLIS)
    }

    @Test
    fun theMotorRunsWithoutAGapAndFollowsTheCurveWithinOneStep() {
        val run = play(shot, 700)
        for (now in 0L until 501L) {
            val running = run.running[now.toInt()]
            assertTrue("idle at $now ms", running > 0)
            // What runs is what the title asked for at most one step before.
            val earliest = maxOf(0L, now - RumbleMotor.STEP_MILLIS)
            val asked = (earliest..now).map { targetAt(shot, it) }
            assertTrue("$running at $now ms, asked $asked", running in asked)
        }
    }

    @Test
    fun twiceTheFrameRateIsNotTwiceTheVibrations() {
        // The same curve at 120 frames a second: a speed between each two.
        val fast = buildList {
            for ((a, b) in shot.zipWithNext()) {
                add(a)
                add((a.first + b.first) / 2 to (a.second + b.second) / 2)
            }
            add(shot.last())
        }
        val slow = play(shot, 700).starts.size
        val quick = play(fast, 700).starts.size
        assertTrue("$slow at 60, $quick at 120", quick <= slow + 1)
    }

    @Test
    fun sustainedFireKeepsTheMotorRunningUntilTheTitleLetsGo() {
        // The Flip 2's 1.5 s burst: the heavy motor held at full speed for 1.5 s, then the fall.
        val run = play(listOf(0L to 0xFFFF, 1500L to 0x6000, 1600L to 0), 2000)
        for (now in 0 until 1600) assertTrue("idle at $now ms", run.running[now] > 0)
        assertEquals(listOf(1600L), run.cancels)
    }

    @Test
    fun aTitleThatStopsCallingIsLetGo() {
        val until = RumbleMotor.HOLD_MILLIS + 1000
        val run = play(listOf(0L to 0x8000), until)
        val amplitude = RumbleMotor.amplitudeOf(0x8000)
        assertTrue(run.starts.all { it.second == amplitude })
        for (now in 0 until RumbleMotor.HOLD_MILLIS.toInt()) assertTrue("idle at $now ms", run.running[now] > 0)
        val last = run.starts.last().first
        assertTrue(last < RumbleMotor.HOLD_MILLIS)
        for (now in (last + RumbleMotor.ONE_SHOT_MILLIS).toInt()..until.toInt()) assertEquals(0, run.running[now])
    }

    @Test
    fun aShotDuringAFallStartsAtOnce() {
        val speeds = listOf(0L to 0xFFFF, 100L to 0x6000, 110L to 0x5000, 120L to 0xFFFF, 400L to 0)
        val run = play(speeds, 500)
        assertTrue(run.starts.contains(120L to 255))
    }

    @Test
    fun amplitudes() {
        assertEquals(0, RumbleMotor.amplitudeOf(0))
        assertEquals(0, RumbleMotor.amplitudeOf(-5))
        assertEquals(1, RumbleMotor.amplitudeOf(1))
        assertEquals(255, RumbleMotor.amplitudeOf(0xFFFF))
    }
}
