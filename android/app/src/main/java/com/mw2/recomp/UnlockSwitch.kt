package com.mw2.recomp

/**
 * Settings, "Unlock everything", as a run is given it (docs/unlocks.md).
 *
 * One switch for every title, MW2_UNLOCK_ALL: "1" is on and "0" is off. It is
 * always written, and never as empty: the runtime takes an unset or empty
 * switch as on (runtime/unlock_switch.h), so that a desktop player who never
 * set it has everything, and only "0" gives the game's own progression back.
 */
object UnlockSwitch {
    const val NAME = "MW2_UNLOCK_ALL"

    /** The switches in the order they are set. */
    fun forRun(unlockEverything: Boolean): List<Pair<String, String>> =
        listOf(NAME to if (unlockEverything) "1" else "0")
}
