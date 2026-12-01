package com.mw2.recomp

import org.junit.Assert.assertEquals
import org.junit.Test

/**
 * The guided setup's steps for an app that takes its player's map packs and
 * for one that does not (Dlc.offered), with and without a title update the
 * game is none without (TitleUpdate.required): an app without packs is never
 * asked for them, and the last step's number is the count's.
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
        assertEquals(3, Setup.steps(dlcOffered = true, updateRequired = false))
        assertEquals(2, Setup.steps(dlcOffered = false, updateRequired = false))
        assertEquals(4, Setup.steps(dlcOffered = true, updateRequired = true))
        for (offered in listOf(true, false)) {
            for (update in listOf(true, false)) {
                assertEquals(1, Setup.number(Setup.Step.DISC, offered, update))
                assertEquals(1, Setup.number(Setup.Step.SECOND_DISC, offered, update))
                assertEquals(if (update) 3 else 2, Setup.number(Setup.Step.BUILD, offered, update))
                // The last step's number is the count's: "step 2 of 2" is never "3 of 2".
                assertEquals(Setup.steps(offered, update), Setup.number(Setup.Step.DONE, offered, update))
            }
        }
        assertEquals(2, Setup.number(Setup.Step.UPDATE, dlcOffered = true, updateRequired = true))
        assertEquals(3, Setup.number(Setup.Step.DLC, dlcOffered = true, updateRequired = false))
        assertEquals(4, Setup.number(Setup.Step.DLC, dlcOffered = true, updateRequired = true))
    }

    @Test
    fun thisAppsSetupFollowsWhatItOffers() {
        assertEquals(Setup.steps(Dlc.offered), Setup.STEPS)
        assertEquals(Setup.STEPS, Setup.number(Setup.Step.DONE))
    }

    @Test
    fun blackOpsTakesNoPacks() {
        if (BuildConfig.APPLICATION_ID.startsWith("com.bo1.")) assertEquals(false, Dlc.offered)
    }

    // World at War's packs need its title update, which the port does not run (docs/WAW-BRINGUP.md).
    @Test
    fun worldAtWarTakesNoPacksAndHasTwoSteps() {
        if (!BuildConfig.APPLICATION_ID.startsWith("com.waw.")) return
        assertEquals(false, Dlc.offered)
        assertEquals(2, Setup.STEPS)
        assertEquals(2, Setup.number(Setup.Step.DONE))
    }
}
