package com.mw2.recomp

import android.content.Context
import java.io.IOException
import java.text.NumberFormat
import java.nio.ByteBuffer
import java.nio.channels.FileChannel
import java.security.MessageDigest
import java.util.Locale
import kotlin.concurrent.thread

/**
 * Whether a disc image is the supported disc as a whole image of it is, told
 * before the game is built from it, and the facts the dirty-disc message
 * names afterwards (DirtyDisc).
 *
 * A game that cannot read part of its disc reports a "dirty disc" and quits;
 * players whose images were cut short by a download, or repacked by a
 * download site, took that for a driver's crash. So the image picked in the
 * setup is held to the image these apps were made and tested with:
 *
 *  - its size, against the whole image's ([Disc.size], every title's in
 *    [disc]) and that of an image of the game partition alone
 *    ([Disc.partitionSize], the other layout dumping tools write), at the
 *    partition's offset in each ([Layout]);
 *  - that every file and folder of the disc lies inside the image
 *    (DiscImage.farthest): an image shorter than that is cut short, whatever
 *    its layout. Only the folders are read, so this takes a moment;
 *  - for an image of the whole disc's size, its SHA-256 against the tested
 *    image's, in the background with progress ([DiscHash]): eight gigabytes
 *    are read, a minute or more, so the build is not held for it.
 *
 * An image that differs is warned about, never refused: one rebuilt or
 * trimmed by a tool, or of another pressing, can hold the same files, and
 * the executables are checked by their own hashes regardless (DiscRefusal).
 */
object DiscCheck {

    /** Where the game partition starts in a whole image of a disc of the second Xbox 360 format (XGD2), and of the third (XGD3). */
    const val XGD2 = 0xFD90000L
    const val XGD3 = 0x2080000L

    /**
     * The supported disc as the whole image of it these apps were made with
     * has it: its [size], where its game partition starts ([partition]), and
     * the SHA-256 of the whole image ([sha256]).
     */
    class Disc(val size: Long, val partition: Long, val sha256: String) {
        /** The size of an image of the game partition alone. */
        val partitionSize: Long get() = size - partition
    }

    /**
     * The supported disc of the game [title] (Title.titleId), [install]
     * Advanced Warfare's install disc; null for a game this project has no
     * app of.
     */
    fun disc(title: Long = Title.titleId, install: Boolean = false): Disc? = when (title) {
        // Modern Warfare 2, version 1.0.557.
        0x41560817L -> Disc(7_838_695_424L, XGD2, "2b15c3c463d7d7045a42a58676b3b43a90b938475d124b8394c63362dc13a324")
        0x415608CBL -> Disc(8_738_846_720L, XGD3, "ba144683af2d4e0ce3ba94b853e16e8c5beb317d6cc9bb1ec7b392f78f3153be")
        0x415607E6L -> Disc(7_835_492_352L, XGD2, "df936bd0d0f008ca3daef94abcc56cfd795b2fdca12a899561d8b110a242d6c0")
        0x4156081CL -> Disc(7_835_492_352L, XGD2, "6064e91ab3acd7b7795d97df60b04e2cad1e0dbfaaa1653b1799cf6c195a8f3e")
        0x41560855L -> Disc(7_838_695_424L, XGD2, "fd59bc115e547213b7d656a98d92aeba70162952a355146c8cac00da23a95479")
        0x41560914L ->
            if (install) Disc(8_738_846_720L, XGD3, "3c7bdcbf5e4674e7dbe2e2914718e3bc4c208d26b078417ef9d4211020b2e4d3")
            else Disc(8_738_846_720L, XGD3, "3a43f7a113ab8f8582bc5e017f567f4707e119d1fa48a1d8ed86d31af50bcba2")
        0x4156091DL -> Disc(8_738_846_720L, XGD3, "0b991148d5c7d8e3e933b32119c7244e995c8ed1d950217c334c0d8b8f2ba2e4")
        else -> null
    }

    /** How an image holds the disc. */
    enum class Layout {
        /** The whole disc: the supported disc's size, its game partition where the disc has it. */
        WHOLE,

        /** The game partition alone, untrimmed. */
        PARTITION,

        /** Neither: rebuilt, trimmed, cut short, padded, or another disc. */
        OTHER,
    }

    /** The layout of an image of [size] bytes whose game partition starts at [base], held to [disc]. */
    fun layoutOf(size: Long, base: Long, disc: Disc): Layout = when {
        size == disc.size && base == disc.partition -> Layout.WHOLE
        size == disc.partitionSize && base == 0L -> Layout.PARTITION
        else -> Layout.OTHER
    }

    /**
     * What was found of [image]: its [size], where its game partition starts
     * ([base]) and where its files end ([farthest]), held to [disc].
     */
    class Result(val image: String, val disc: Disc, val size: Long, val base: Long, val farthest: Long) {
        val layout: Layout get() = layoutOf(size, base, disc)

        /** The bytes the disc's files need past the image's end: 0 for an image that holds them all. */
        val missing: Long get() = (farthest - size).coerceAtLeast(0L)

        /** Whether the image is the supported disc's size in one of its layouts and holds every file. */
        val matches: Boolean get() = layout != Layout.OTHER && missing == 0L

        /** In English, for the setup's report. */
        override fun toString(): String =
            "$size bytes, game partition at 0x${java.lang.Long.toHexString(base)}, files end at $farthest; " +
                "the supported disc is ${disc.size} bytes whole or ${disc.partitionSize} as its game partition: " +
                "layout ${layout.name.lowercase()}" + (if (missing > 0) ", cut short by $missing bytes" else "")
    }

    /** [image] read as a disc image held to [disc]. Throws what DiscImage throws. */
    fun check(channel: FileChannel, image: String, disc: Disc): Result {
        val read = DiscImage(channel)
        return Result(image, disc, read.size(), read.base, read.farthest())
    }

    /**
     * [image] held to this game's supported disc, of [kind] (Advanced
     * Warfare's install disc is held to its own); null when the image cannot
     * be read or the game has no known disc. Reads the image's folders, so
     * not for the main thread.
     */
    internal fun check(context: Context, image: String, kind: DiscImage.Kind): Result? {
        val disc = disc(Title.titleId, install = kind == DiscImage.Kind.INSTALL) ?: return null
        return try {
            DiscImage.open(context, image).use { check(it, image, disc) }
        } catch (_: Throwable) {
            null
        }
    }

    /**
     * What the player is told of an image that does not [Result.matches]:
     * its size against the supported disc's in both layouts, how much it is
     * cut short where it is, and what was checked -- so one whose image was
     * rebuilt by a tool knows it may still be fine.
     */
    fun warning(context: Context, result: Result): String {
        val numbers = NumberFormat.getIntegerInstance()
        val game = Setup.gameName(context) ?: context.getString(R.string.game_title)
        val name = DiscImage.label(context, result.image).substringAfterLast('/')
        return buildString {
            append(context.getString(R.string.disc_check_size, name, numbers.format(result.size), game,
                numbers.format(result.disc.size), numbers.format(result.disc.partitionSize)))
            if (result.missing > 0) append("\n\n").append(context.getString(R.string.disc_check_cut, numbers.format(result.missing)))
            append("\n\n").append(context.getString(R.string.disc_check_checked))
        }
    }

    /**
     * The SHA-256 of all of [channel], as lowercase hexadecimal; null when
     * [cancelled] said to stop. [progress] is told the bytes read and the
     * total as it goes.
     */
    fun sha256(channel: FileChannel, progress: (Long, Long) -> Unit, cancelled: () -> Boolean): String? {
        val digest = MessageDigest.getInstance("SHA-256")
        val total = channel.size()
        val buffer = ByteBuffer.allocate(1 shl 20)
        var done = 0L
        while (done < total) {
            if (cancelled()) return null
            buffer.clear()
            val read = channel.read(buffer, done)
            if (read <= 0) throw IOException("the image ended at $done of $total bytes")
            digest.update(buffer.array(), 0, read)
            done += read
            progress(done, total)
        }
        return digest.digest().joinToString("") { "%02x".format(Locale.US, it) }
    }
}

/**
 * The image's SHA-256 against the supported disc's, in the background: for
 * the game disc's image the game is played from and Advanced Warfare's
 * install disc's, each of the whole disc's size (DiscCheck.Layout.WHOLE);
 * another layout cannot have the same bytes. Started by the setup once an
 * image is taken, stopped when a run starts so the game does not wait for
 * the card; what came of it is kept (Prefs.discHashes) and said by the setup
 * and by the dirty-disc message.
 */
object DiscHash {

    /** What an image's SHA-256 says. */
    enum class Verdict { SAME, DIFFERS }

    /** Of a hundred, how far the image being read is; below zero when none is. */
    @Volatile
    var percent = -1
        private set

    /** The verdicts this process knows of, by image: what the setup's screen says without reading anything. */
    @Volatile
    var found: Map<String, Verdict> = emptyMap()
        private set

    @Volatile
    private var stop = false

    /** An image was taken while the worker ran: it looks again once done. */
    @Volatile
    private var again = false
    private var worker: Thread? = null

    /** The images kept with their verdicts: a line each of image, size and verdict. */
    fun parse(text: String): Map<String, Pair<Long, Verdict>> = text.lines().mapNotNull { line ->
        val parts = line.split('\t')
        val verdict = parts.getOrNull(2)?.let { name -> Verdict.entries.firstOrNull { it.name == name } }
        val size = parts.getOrNull(1)?.toLongOrNull()
        if (parts.size != 3 || parts[0].isEmpty() || verdict == null || size == null) null else parts[0] to (size to verdict)
    }.toMap()

    fun format(verdicts: Map<String, Pair<Long, Verdict>>): String =
        verdicts.entries.joinToString("\n") { (image, value) -> "$image\t${value.first}\t${value.second.name}" }

    /** What was found of [image] of [size] bytes, or null when it was not read whole (or has changed size since). */
    fun verdict(prefs: Prefs, image: String, size: Long): Verdict? =
        parse(prefs.discHashes)[image]?.takeIf { it.first == size }?.second

    /** Reads every image the game is played from that has no verdict yet, one at a time; one taken meanwhile is read after. */
    @Synchronized
    fun start(context: Context) {
        stop = false
        if (worker != null) {
            again = true
            return
        }
        val app = context.applicationContext
        worker = thread(name = "disc-hash", isDaemon = true, priority = Thread.MIN_PRIORITY) {
            try {
                val prefs = Prefs(app)
                do {
                    again = false
                    val images = listOf(prefs.discImage to DiscImage.Kind.GAME, prefs.installDiscImage to DiscImage.Kind.INSTALL)
                    for ((image, kind) in images) {
                        if (image.isEmpty() || stop) continue
                        hash(app, prefs, image, kind)
                    }
                    // Ends under the lock start takes, so an image taken as it ends is not missed.
                } while (synchronized(this) { (again && !stop).also { more -> if (!more) worker = null } })
            } finally {
                percent = -1
                synchronized(this) { if (worker === Thread.currentThread()) worker = null }
            }
        }
    }

    /** Stops the reading, which starts again from the beginning the next time. */
    fun stop() {
        stop = true
    }

    private fun hash(context: Context, prefs: Prefs, image: String, kind: DiscImage.Kind) {
        val disc = DiscCheck.disc(Title.titleId, install = kind == DiscImage.Kind.INSTALL) ?: return
        try {
            DiscImage.open(context, image).use { channel ->
                val size = channel.size()
                verdict(prefs, image, size)?.let { found = found + (image to it); return }
                if (DiscCheck.check(channel, image, disc).layout != DiscCheck.Layout.WHOLE) return
                percent = 0
                // Stopped, or the image was replaced by another meanwhile.
                val sha = DiscCheck.sha256(channel, { done, total -> percent = (done * 100 / total).toInt() }, {
                    stop || (image != prefs.discImage && image != prefs.installDiscImage)
                }) ?: return
                val verdict = if (sha == disc.sha256) Verdict.SAME else Verdict.DIFFERS
                prefs.discHashes = format(parse(prefs.discHashes).filterKeys { it == prefs.discImage || it == prefs.installDiscImage } + (image to (size to verdict)))
                found = found + (image to verdict)
                GameBuild.logLine(context, "disc image ${DiscImage.label(context, image)}: SHA-256 $sha, ${if (verdict == Verdict.SAME) "the supported disc's" else "not the supported disc's (${disc.sha256})"}")
            }
        } catch (_: Throwable) {
            // Gone or unreadable meanwhile: the setup says that itself.
        }
    }
}
