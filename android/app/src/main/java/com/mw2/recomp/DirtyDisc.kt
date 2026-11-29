package com.mw2.recomp

import android.content.Context
import java.text.NumberFormat

/**
 * The game's own disc read error, said when the player is back on the
 * launcher.
 *
 * A title that cannot read part of its disc calls XamShowDirtyDiscErrorUI
 * and quits; the runtime logs "the title reported a dirty disc"
 * (runtime/kernel/xam.cpp), the run's process ends by itself with exit code
 * 0, and the app closed without a word -- so players with a damaged,
 * incomplete or repacked image took it for the graphics driver. The newest
 * run in game.log is read when the launcher comes back, and a run that
 * reported one is told of once ([Prefs.dirtyDiscSeen], by its process).
 */
object DirtyDisc {

    /** The runtime's line (runtime/kernel/xam.cpp, XamShowDirtyDiscErrorUI). */
    const val LINE = "the title reported a dirty disc"

    private const val RUN_MARKER = "===== new run, pid "

    /** The process of [gameLog]'s newest run when that run reported a dirty disc; null when it did not, or there is none. */
    fun reportedBy(gameLog: String): Int? {
        val start = gameLog.lastIndexOf(RUN_MARKER)
        if (start < 0) return null
        val run = gameLog.substring(start)
        if (!run.contains(LINE)) return null
        return run.substring(RUN_MARKER.length).substringBefore(' ').toIntOrNull()
    }

    /** The run to tell the player of, or null: one already told of is not told again. Reads game.log, so not for the main thread. */
    fun pending(context: Context, prefs: Prefs): Int? =
        reportedBy(DriverRescue.gameLog(context))?.takeIf { it != prefs.dirtyDiscSeen }

    /** An image the game is played from: what the player calls it, its size (below zero: unknown) and its SHA-256's verdict. */
    class Image(val label: String, val size: Long, val verdict: DiscHash.Verdict?)

    /** Every image the game is played from, as the message names them. Opens them, so not for the main thread. */
    fun images(context: Context, prefs: Prefs): List<Image> =
        listOf(prefs.discImage, prefs.installDiscImage).filter { it.isNotEmpty() }.map { image ->
            val size = try {
                DiscImage.open(context, image).use { it.size() }
            } catch (_: Throwable) {
                -1L
            }
            Image(DiscImage.label(context, image).substringAfterLast('/'), size, if (size < 0) null else DiscHash.verdict(prefs, image, size))
        }

    /**
     * Whether the images the game is played from were all found to be the
     * supported disc byte for byte: the dirty disc is then not theirs.
     */
    fun imagesVerified(images: List<Image>): Boolean = images.isNotEmpty() && images.all { it.verdict == DiscHash.Verdict.SAME }

    /** What the message says, for the [images] the game is played from. */
    fun message(context: Context, images: List<Image>): String {
        val game = Setup.gameName(context) ?: context.getString(R.string.game_title)
        if (imagesVerified(images)) return context.getString(R.string.dirty_disc_message_same, game)
        val numbers = NumberFormat.getIntegerInstance()
        val expected = DiscCheck.disc()?.size
        return buildString {
            append(context.getString(R.string.dirty_disc_message, game))
            if (expected != null) append(' ').append(context.getString(R.string.dirty_disc_expected, numbers.format(expected)))
            for (image in images) {
                if (image.size < 0) continue
                append("\n\n").append(context.getString(R.string.dirty_disc_your_file, image.label, numbers.format(image.size)))
                if (image.verdict == DiscHash.Verdict.DIFFERS) append(' ').append(context.getString(R.string.dirty_disc_differs))
            }
        }
    }
}
