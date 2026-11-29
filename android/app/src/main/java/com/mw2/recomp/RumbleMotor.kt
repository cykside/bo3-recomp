package com.mw2.recomp

/**
 * The phone's vibrator driven as the console's rumble motor.
 *
 * The title sets the motors once a frame (XamInputSetState), and a shot's
 * rumble is a curve that falls a little every frame: Call of Duty 4's M4 in
 * The Bog, traced on Windows (MW2_RUMBLE_TRACE), is 30 frames from full speed
 * to rest, a new speed each one. Starting a new vibration for each of them
 * stops and restarts the phone's motor 60 to 120 times a second, which is
 * felt as a stutter rather than a curve. So a speed that rises (a shot) starts
 * at once, a fall to rest stops at once, and a speed that only falls is
 * applied at most every [STEP_MILLIS], the vibration already running carrying
 * on in between. A 360 motor keeps its speed until the next call; a one-shot
 * vibration ends by itself, so a speed held for longer than [ONE_SHOT_MILLIS]
 * is started again before it ends: sustained fire holds the heavy motor at
 * full speed for as long as the trigger is (1.5 s for a 1.5 s burst on the
 * Flip 2), and the app's single 160 ms vibration left the rest of it still.
 * The caller stops it when the game goes to the background ([reset]); a title
 * that stops calling without that (hung) is let go [HOLD_MILLIS] after it
 * last changed its speed.
 *
 * Pure arithmetic over times the caller gives: the caller tells [set] each
 * speed, asks [poll] what to do now, and calls again at [nextAt].
 */
class RumbleMotor {
    private var target = 0              // the amplitude the title asks for, 0 at rest
    private var playing = 0             // the amplitude of the vibration running, 0 for none
    private var startedAt = 0L          // when that vibration was started
    private var setAt = 0L              // when the title last changed its speed

    /** The title's speed at [now]: the faster motor's, 0..65535. */
    fun set(now: Long, strength: Int) {
        val amplitude = amplitudeOf(strength)
        if (amplitude == target) return
        target = amplitude
        setAt = now
    }

    /**
     * What to do at [now]: [NOTHING], [CANCEL], or an amplitude (1..255) for a
     * vibration of [ONE_SHOT_MILLIS] to start in place of the one running.
     */
    fun poll(now: Long): Int {
        if (target == 0) {
            if (playing == 0) return NOTHING
            playing = 0
            return CANCEL
        }
        val due = when {
            playing == 0 || target > playing -> true
            target != playing -> now - startedAt >= STEP_MILLIS
            else -> now - startedAt >= RENEW_MILLIS && now - setAt < HOLD_MILLIS
        }
        if (!due) return NOTHING
        playing = target
        startedAt = now
        return playing
    }

    /** When [poll] has something to do next without a new [set], or [NOT_YET]. */
    fun nextAt(): Long = when {
        target == 0 -> if (playing == 0) NOT_YET else startedAt
        playing == 0 || target > playing -> startedAt
        target != playing -> startedAt + STEP_MILLIS
        startedAt + RENEW_MILLIS < setAt + HOLD_MILLIS -> startedAt + RENEW_MILLIS
        else -> NOT_YET
    }

    /** At rest at once, nothing running: the activity is going or the setting was turned off. */
    fun reset() {
        target = 0
        playing = 0
    }

    companion object {
        /** How long each vibration runs unless replaced: the app's since the first Android build. */
        const val ONE_SHOT_MILLIS = 160L

        /** The shortest time between two vibrations for a speed that only falls: three frames at 60. */
        const val STEP_MILLIS = 50L

        /** A held speed is started again this long into its vibration, before that one ends. */
        const val RENEW_MILLIS = 120L

        /** How long a speed the title stopped changing is held for. */
        const val HOLD_MILLIS = 10_000L

        const val NOTHING = -1
        const val CANCEL = 0
        const val NOT_YET = Long.MAX_VALUE

        /** The vibrator's amplitude for a motor speed: 0 at rest, else 1..255. */
        fun amplitudeOf(strength: Int): Int =
            if (strength <= 0) 0 else (strength * 255 / 65535).coerceIn(1, 255)
    }
}
