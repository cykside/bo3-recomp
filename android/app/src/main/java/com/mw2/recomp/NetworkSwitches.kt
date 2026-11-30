package com.mw2.recomp

/**
 * The runtime's network switches for a run of a title that reaches other
 * players (Title.networked), from Settings, NETWORK (docs/switches.md).
 */
object NetworkSwitches {

    /**
     * What the runtime is given as MW2_NETWORK: the relay ("server") when
     * Online is chosen and there is an address for one, else the local
     * network ("lan"), which needs nothing set up; "none" for no network.
     */
    fun backend(networkMode: String, relayAddress: String): String = when (networkMode) {
        Prefs.NETWORK_OFF -> "none"
        Prefs.NETWORK_LAN -> "lan"
        else -> if (relayAddress.isBlank()) "lan" else "server"
    }

    /**
     * The switches in the order they are set. A public relay asks for no
     * password.
     *
     * MW2_LIVE, signed in to Live: the runtime signs Modern Warfare 3's and
     * Advanced Warfare's multiplayer and Black Ops III in on a relay and
     * not otherwise when it is unset or empty (runtime/online/service.cpp,
     * online::Live).
     * - Black Ops III, both executables [bo3]: the NETWORK choice alone,
     *   written out so that neither Modern Warfare 3's switch nor anything
     *   an earlier run left decides it: signed in on a relay (Play Online),
     *   signed out on the local network and with no network (Play Local's
     *   Find LAN Game).
     * - Modern Warfare 3's multiplayer [mw3Multiplayer]: its own switch
     *   [liveSignIn] signs it in on the local network as well; off leaves
     *   it to the runtime.
     * - every other multiplayer: not written, the runtime's own default.
     */
    fun forRun(
        networkMode: String,
        relayAddress: String,
        bo3: Boolean,
        mw3Multiplayer: Boolean,
        liveSignIn: Boolean,
    ): List<Pair<String, String>> {
        val backend = backend(networkMode, relayAddress)
        val switches = mutableListOf(
            "MW2_NETWORK" to backend,
            "MW2_SERVER" to if (backend == "server") relayAddress else "",
            "MW2_SERVER_PASSWORD" to "",
        )
        when {
            bo3 -> switches += "MW2_LIVE" to if (backend == "server") "1" else "0"
            mw3Multiplayer -> switches += "MW2_LIVE" to if (liveSignIn) "1" else ""
        }
        return switches
    }
}
