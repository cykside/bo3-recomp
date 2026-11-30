package com.mw2.recomp

import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * The player who is sent to Settings by Android's question about the build
 * tools and turns on "Allow from this source" comes back to an installer
 * that has closed, with the session aborted or left unanswered. The build
 * tools are then asked for again, once, and not given up on until Retry.
 */
class ToolchainInstallTest {
    private val aborted = ToolchainInstall.Result.Failed("INSTALL_FAILED_ABORTED: User rejected permissions", aborted = true)
    private val failed = ToolchainInstall.Result.Failed("INSTALL_FAILED_INSUFFICIENT_STORAGE")

    @Test
    fun anAbortAfterAllowingTheAppAsksAgain() {
        assertTrue(ToolchainInstall.retriesAfterSettings(aborted, allowedAtCommit = false, allowedNow = true))
    }

    @Test
    fun anAbortWithTheAppStillNotAllowedIsTheAnswerNo() {
        assertFalse(ToolchainInstall.retriesAfterSettings(aborted, allowedAtCommit = false, allowedNow = false))
    }

    @Test
    fun anAbortOfASessionCommittedWithThePermissionIsNeverRepeated() {
        assertFalse(ToolchainInstall.retriesAfterSettings(aborted, allowedAtCommit = true, allowedNow = true))
    }

    @Test
    fun otherFailuresAndOtherAnswersAreNotRepeated() {
        assertFalse(ToolchainInstall.retriesAfterSettings(failed, allowedAtCommit = false, allowedNow = true))
        assertFalse(ToolchainInstall.retriesAfterSettings(ToolchainInstall.Result.Installed, allowedAtCommit = false, allowedNow = true))
        assertFalse(ToolchainInstall.retriesAfterSettings(ToolchainInstall.Result.Asked, allowedAtCommit = false, allowedNow = true))
    }

    @Test
    fun theQuestionIsPutOnceAndAgainWhenTheAppWasAllowedMeanwhile() {
        assertTrue(ToolchainInstall.asksNow(asked = false, allowedAtAsk = true, allowedNow = true))
        assertFalse(ToolchainInstall.asksNow(asked = true, allowedAtAsk = true, allowedNow = true))
        assertFalse(ToolchainInstall.asksNow(asked = true, allowedAtAsk = false, allowedNow = false))
        assertTrue(ToolchainInstall.asksNow(asked = true, allowedAtAsk = false, allowedNow = true))
    }
}
