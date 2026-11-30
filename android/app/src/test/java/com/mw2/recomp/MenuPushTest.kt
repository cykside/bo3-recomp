package com.mw2.recomp

import org.junit.Assert.assertEquals
import org.junit.Test

/**
 * The in-game menu's rule for a push across a row (MenuPush): it changes the
 * row's value only while the pad points neither up nor down.
 */
class MenuPushTest {
    @Test
    fun aPushAcrossOnItsOwnIsOneStep() {
        assertEquals(1, MenuPush.across(1, 0, 0))
        assertEquals(-1, MenuPush.across(-1, 0, 0))
        // From one side straight to the other.
        assertEquals(-1, MenuPush.across(-1, 1, 0))
    }

    @Test
    fun aPushHeldIsNotAnotherStepAndLettingGoIsNone() {
        assertEquals(0, MenuPush.across(1, 1, 0))
        assertEquals(0, MenuPush.across(0, 1, 0))
        assertEquals(0, MenuPush.across(0, 0, 0))
    }

    @Test
    fun aThumbRollingOffDownOntoRightChangesNoValue() {
        // Down, then down and right together, then right alone as down lets go: the hat's three events.
        var pushedX = 0
        var steps = 0
        for ((x, y) in listOf(0 to 1, 1 to 1, 1 to 0, 0 to 0)) {
            if (MenuPush.across(x, pushedX, y) != 0) steps++
            pushedX = x
        }
        assertEquals(0, steps)
    }

    @Test
    fun aPushAcrossAfterTheRowPushIsOverCounts() {
        var pushedX = 0
        var steps = 0
        for ((x, y) in listOf(0 to 1, 0 to 0, 1 to 0, 0 to 0)) {
            steps += MenuPush.across(x, pushedX, y)
            pushedX = x
        }
        assertEquals(1, steps)
    }
}
