package com.mw2.recomp

import android.content.Context
import android.os.Environment
import java.io.File

/**
 * A game played from its disc image that has lost the image: the game folder
 * holds the executables alone, and Prefs.discImage is empty. Started so, the
 * title finds none of its files ("Could not find zone 'D:\code_post_gfx.ff'"),
 * starts itself again to show the error, fails at once again ("Could not load
 * default asset '$white'") and goes on doing that without a word -- World at
 * War on the owner's AYN Thor, which opened and closed until it was stopped.
 *
 * The image is looked for where it was and where players leave one, and taken
 * again when it is this game's; otherwise the run is not started and the
 * player is asked to choose it (GameActivity).
 */
object DiscRecovery {

    /**
     * Whether [folder] holds the game's files and not just its executables:
     * as many bytes as the smallest disc of these games. A game played from
     * its image has the executables (and the update's few files, for a title
     * update) there, tens of megabytes; a copied game has gigabytes.
     */
    fun holdsGame(folder: File): Boolean {
        var bytes = 0L
        val pending = ArrayDeque(listOf(folder))
        while (pending.isNotEmpty()) {
            for (entry in pending.removeLast().listFiles().orEmpty()) {
                if (entry.isDirectory) pending.addLast(entry)
                else bytes += entry.length()
                if (bytes >= DiscImage.SMALLEST) return true
            }
        }
        return false
    }

    /** Whether the game set up in [gameDirectory] with [discImage] needs an image it has not got. */
    fun needed(gameDirectory: String, discImage: String): Boolean =
        discImage.isEmpty() && gameDirectory.isNotEmpty() && File(gameDirectory).isDirectory && !holdsGame(File(gameDirectory))

    /**
     * The images to try, in order: those the game was played from or the
     * player chose before ([known]), then those found ([found]); each once.
     */
    fun order(known: List<String>, found: List<String>): List<String> = (known + found).filter { it.isNotEmpty() }.distinct()

    /**
     * Takes this game's disc image again for a game that needs one
     * ([needed]): the one it was last played from or the player chose, an
     * image in that one's folder, in a Download folder of the device or a
     * memory card, and with [deep] anywhere a player keeps one
     * (DiscImage.search). An image the game was played from before is taken
     * when it is this game's disc; one found elsewhere only when it is also
     * the supported disc as a whole image of it is (DiscCheck). Returns the
     * image taken, or null. Reads folders and images: not for the main
     * thread with [deep].
     */
    fun recover(context: Context, prefs: Prefs, deep: Boolean): String? {
        if (!needed(prefs.gameDirectory, prefs.discImage)) return null
        val known = listOf(prefs.lastDiscImage, prefs.chosenImage).filter { it.isNotEmpty() }
        val folders = (known.filterNot { DiscImage.isDocument(it) }.mapNotNull { File(it).parentFile } +
            DiscImage.storages(context).map { File(it, Environment.DIRECTORY_DOWNLOADS) }).distinct()
        val found = folders.flatMap { folder -> DiscImage.inFolder(context, folder).games.map { it.path } } +
            (if (deep) DiscImage.search(context).games.map { it.path } else emptyList())
        val image = order(known, found).firstOrNull { fits(context, it, before = it in known) } ?: return null
        prefs.discImage = image
        Trail.note(context, "disc: the game folder had no disc image; took ${DiscImage.label(context, image)} again")
        return image
    }

    private fun fits(context: Context, image: String, before: Boolean): Boolean {
        val source = DiscImage.source(context, image) ?: return false
        DiscImage.close(source)
        if (DiscImage.kindOf(context, image) != DiscImage.Kind.GAME) return false
        return before || DiscCheck.check(context, image, DiscImage.Kind.GAME)?.matches != false
    }
}
