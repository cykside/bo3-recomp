package com.mw2.recomp

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * FrameRates with the screens the project has and one it has not: the K56
 * (one 60 Hz mode, Mali-G57 with one core), the AYN Thor (60 and 120), and a
 * panel with a 50 Hz mode, the only kind 25 is shown evenly on.
 */
class FrameRatesTest {

    private val k56 = listOf(60f)
    private val thor = listOf(60f, 120f)
    private val fiftyToo = listOf(50f, 60f)

    @Test
    fun aSmallChipIsOfferedTwentyWhereTheScreenShowsItEvenly() {
        assertEquals(listOf(20, 30, 60), FrameRates.limits(k56, small = true, saved = 0))
        assertEquals(listOf(20, 30, 60, 90, 120), FrameRates.limits(thor, small = true, saved = 0))
        assertEquals(listOf(20, 25, 30, 60), FrameRates.limits(fiftyToo, small = true, saved = 0))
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
    fun twentyFiveIsUnevenOnSixtyHertz() {
        assertTrue(FrameRates.even(20, k56))
        assertTrue(FrameRates.even(30, k56))
        assertFalse(FrameRates.even(25, k56))
        assertTrue(FrameRates.even(25, fiftyToo))
        assertTrue(FrameRates.even(60, listOf(119.88f)))
        // Faster than any mode: not a whole number of blanks.
        assertFalse(FrameRates.even(90, k56))
    }

    @Test
    fun aSmallChipsAutoMayGoDownToTwenty() {
        assertEquals(listOf(60, 30, 20), FrameRates.steps(k56, small = true))
        assertEquals(listOf(60, 30), FrameRates.steps(k56, small = false))
        assertEquals(listOf(120, 60, 40, 30, 20), FrameRates.steps(thor, small = true))
        assertEquals(listOf(120, 60, 30), FrameRates.steps(thor, small = false))
        // No mode read: the 60 the screen is taken for.
        assertEquals(listOf(60), FrameRates.steps(emptyList(), small = true))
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
