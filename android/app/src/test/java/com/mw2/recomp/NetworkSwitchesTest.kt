package com.mw2.recomp

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Test

/**
 * Settings, NETWORK, as each title's run is given it: the service, the
 * relay, and whether the title signs in to Live (MW2_LIVE).
 */
class NetworkSwitchesTest {

    private val relay = Prefs.DEFAULT_RELAY_ADDRESS

    private fun switches(
        mode: String,
        bo3: Boolean = false,
        mw3Multiplayer: Boolean = false,
        liveSignIn: Boolean = false,
        relayAddress: String = relay,
    ) = NetworkSwitches.forRun(mode, relayAddress, bo3, mw3Multiplayer, liveSignIn).toMap()

    @Test
    fun theServiceFollowsTheChoiceAndOnlineNeedsAnAddress() {
        assertEquals("server", NetworkSwitches.backend(Prefs.NETWORK_ONLINE, relay))
        assertEquals("lan", NetworkSwitches.backend(Prefs.NETWORK_ONLINE, "  "))
        assertEquals("lan", NetworkSwitches.backend(Prefs.NETWORK_LAN, relay))
        assertEquals("none", NetworkSwitches.backend(Prefs.NETWORK_OFF, relay))
    }

    @Test
    fun theRelayIsNamedOnlyWhenItCarriesTheRun() {
        for (bo3 in listOf(false, true)) {
            val online = switches(Prefs.NETWORK_ONLINE, bo3 = bo3)
            assertEquals("server", online["MW2_NETWORK"])
            assertEquals(relay, online["MW2_SERVER"])
            assertEquals("", online["MW2_SERVER_PASSWORD"])
            assertEquals("", switches(Prefs.NETWORK_LAN, bo3 = bo3)["MW2_SERVER"])
            assertEquals("", switches(Prefs.NETWORK_OFF, bo3 = bo3)["MW2_SERVER"])
        }
    }

    @Test
    fun blackOpsIiiSignsInOnTheRelayByDefaultAndNotWithoutIt() {
        // The default choice, Online with the public relay: Play Online.
        assertEquals("1", switches(Prefs.NETWORK_ONLINE, bo3 = true)["MW2_LIVE"])
        assertEquals("0", switches(Prefs.NETWORK_LAN, bo3 = true)["MW2_LIVE"])
        assertEquals("0", switches(Prefs.NETWORK_OFF, bo3 = true)["MW2_LIVE"])
        // Online with the address cleared is the local network.
        assertEquals("0", switches(Prefs.NETWORK_ONLINE, bo3 = true, relayAddress = "")["MW2_LIVE"])
    }

    @Test
    fun modernWarfare3sSwitchDoesNotDecideBlackOpsIii() {
        for (live in listOf(false, true)) {
            assertEquals("1", switches(Prefs.NETWORK_ONLINE, bo3 = true, liveSignIn = live)["MW2_LIVE"])
            assertEquals("0", switches(Prefs.NETWORK_LAN, bo3 = true, liveSignIn = live)["MW2_LIVE"])
            assertEquals("0", switches(Prefs.NETWORK_OFF, bo3 = true, liveSignIn = live)["MW2_LIVE"])
        }
    }

    @Test
    fun modernWarfare3sMultiplayerKeepsItsOwnSwitch() {
        for (mode in Prefs.NETWORK_MODES) {
            // Off leaves it to the runtime, which signs it in on a relay.
            assertEquals("", switches(mode, mw3Multiplayer = true)["MW2_LIVE"])
            assertEquals("1", switches(mode, mw3Multiplayer = true, liveSignIn = true)["MW2_LIVE"])
        }
    }

    @Test
    fun theOtherMultiplayersLeaveSigningInToTheRuntime() {
        // Modern Warfare 2, Call of Duty 4, Advanced Warfare.
        for (mode in Prefs.NETWORK_MODES) for (live in listOf(false, true)) {
            assertFalse(switches(mode, liveSignIn = live).containsKey("MW2_LIVE"))
        }
    }
}
