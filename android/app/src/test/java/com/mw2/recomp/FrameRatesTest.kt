package com.mw2.recomp

import org.junit.Assert.assertEquals
import org.junit.Test

/**
 * FrameRates with the screens the project has: the K56 (one 60 Hz mode,
 * Mali-G57 with one core) and the AYN Thor (60 and 120).
 */
class FrameRatesTest {

    private val k56 = listOf(60f)
    private val thor = listOf(60f, 120f)

    @Test
    fun aSmallChipIsOfferedTwentyAndTwentyFive() {
        assertEquals(listOf(20, 25, 30, 60), FrameRates.limits(k56, small = true, saved = 0))
        assertEquals(listOf(20, 25, 30, 60, 90, 120), FrameRates.limits(thor, small = true, saved = 0))
    }

    @Test
    fun anyOtherChipIsOfferedWhatItWasBefore() {
        assertEquals(listOf(30, 60), FrameRates.limits(k56, small = false, saved = 0))
        assertEquals(listOf(30, 60, 90, 120), FrameRates.limits(listOf(60f, 90f, 120f), small = false, saved = 0))
        assertEquals(listOf(30, 60, 90, 120), FrameRates.limits(listOf(60f, 118.4f), small = false, saved = 0))
    }

    @Test
    fun theSavedLimitIsShownWhateverItIs() {
        assertEquals(listOf(30, 45, 60), FrameRates.limits(k56, small = false, saved = 45))
        // Chosen on a small chip, kept once the chip is no longer taken for one.
        assertEquals(listOf(20, 30, 60), FrameRates.limits(k56, small = false, saved = 20))
    }

    @Test
    fun autoStopsAtThirtyOnEveryChip() {
        // Held to 20 by Auto, the K56 ran its three titles at 14 to 20 frames a second.
        assertEquals(listOf(60, 30), FrameRates.steps(k56))
        assertEquals(listOf(120, 60, 30), FrameRates.steps(thor))
        // No mode read: the 60 the screen is taken for.
        assertEquals(listOf(60), FrameRates.steps(emptyList()))
    }

    @Test
    fun theKernelsCountOfAMalisCores() {
        assertEquals(1, FrameRates.maliCores("Mali-G57 1 cores r0p1 0x9091\nmali0                  22950\n"))
        assertEquals(2, FrameRates.maliCores("Mali-G52 2 cores r1p0 0x7402"))
        assertEquals(10, FrameRates.maliCores("Mali-G710 10 cores r0p0 0xA862"))
        assertEquals(0, FrameRates.maliCores("Adreno 650"))
        assertEquals(0, FrameRates.maliCores("Mali-G57 r0p1"))
        assertEquals(0, FrameRates.maliCores(""))
        assertEquals(0, FrameRates.maliCores(null))
    }
}
