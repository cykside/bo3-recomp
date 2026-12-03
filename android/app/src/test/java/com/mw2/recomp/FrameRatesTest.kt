package com.mw2.recomp

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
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
    fun anAdreno6xxGen1ChipStartsAtSixtyNotTheScreensRate() {
        // A 120 Hz screen on an Adreno 618 (the Poco X3 NFC's chip): the run
        // starts at 60 and may go to 30, never at 120 (docs/drafts/older-hardware.md).
        assertEquals(listOf(60, 30), FrameRates.steps(thor, adreno6xxGen1 = true))
        // A screen with a 90 Hz mode: its half (45) is still a rate the
        // display shows evenly, but nothing above 60 is.
        assertEquals(listOf(60, 45, 30), FrameRates.steps(listOf(60f, 90f, 120f), adreno6xxGen1 = true))
        // A 60 Hz screen on such a chip is the same as any other.
        assertEquals(listOf(60, 30), FrameRates.steps(k56, adreno6xxGen1 = true))
    }

    @Test
    fun theAdreno6xxGen1ClassIsThe615To619() {
        // The kgsl node's text, however the device spaces it.
        assertTrue(FrameRates.adreno6xxGen1("Adreno 618"))
        assertTrue(FrameRates.adreno6xxGen1("Adreno618"))
        assertTrue(FrameRates.adreno6xxGen1("Adreno 615"))
        assertTrue(FrameRates.adreno6xxGen1("Adreno 619\n"))
        assertTrue(FrameRates.adreno6xxGen1("Adreno616"))
        // The rest of the Adreno 6xx are not this class.
        assertFalse(FrameRates.adreno6xxGen1("Adreno 620"))
        assertFalse(FrameRates.adreno6xxGen1("Adreno620"))
        assertFalse(FrameRates.adreno6xxGen1("Adreno 650"))
        assertFalse(FrameRates.adreno6xxGen1("Adreno 610"))
        assertFalse(FrameRates.adreno6xxGen1("Adreno 730"))
        assertFalse(FrameRates.adreno6xxGen1("Mali-G57 1 cores"))
        assertFalse(FrameRates.adreno6xxGen1(""))
        assertFalse(FrameRates.adreno6xxGen1(null))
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
