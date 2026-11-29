package com.mw2.recomp

import org.junit.Assert.assertEquals
import org.junit.Test

/**
 * The guided setup's steps for an app that takes its player's map packs and
 * for one that does not (Dlc.offered): the second is never asked for them,
 * and counts two steps where the first counts three.
 */
class SetupStepsTest {
    @Test
    fun aFirstSetupAsksForThePacksOnce() {
        assertEquals(Setup.Step.DLC, Setup.afterBuild(setupFinished = false, dlcOffered = true))
        assertEquals(Setup.Step.DONE, Setup.afterBuild(setupFinished = true, dlcOffered = true))
    }

    @Test
    fun anAppWithoutPacksIsNeverAsked() {
        assertEquals(Setup.Step.DONE, Setup.afterBuild(setupFinished = false, dlcOffered = false))
        assertEquals(Setup.Step.DONE, Setup.afterBuild(setupFinished = true, dlcOffered = false))
    }

    @Test
    fun theStepsAreCountedWithoutThePacks() {
        assertEquals(3, Setup.steps(dlcOffered = true))
        assertEquals(2, Setup.steps(dlcOffered = false))
        for (offered in listOf(true, false)) {
            assertEquals(1, Setup.number(Setup.Step.DISC, offered))
            assertEquals(1, Setup.number(Setup.Step.SECOND_DISC, offered))
            assertEquals(2, Setup.number(Setup.Step.BUILD, offered))
            // The last step's number is the count's: "step 2 of 2" is never "3 of 2".
            assertEquals(Setup.steps(offered), Setup.number(Setup.Step.DONE, offered))
        }
        assertEquals(3, Setup.number(Setup.Step.DLC, dlcOffered = true))
    }

    @Test
    fun thisAppsSetupFollowsWhatItOffers() {
        assertEquals(Setup.steps(Dlc.offered), Setup.STEPS)
        assertEquals(Setup.STEPS, Setup.number(Setup.Step.DONE))
    }

}
