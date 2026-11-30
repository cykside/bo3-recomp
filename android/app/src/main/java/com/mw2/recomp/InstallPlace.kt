package com.mw2.recomp

import java.io.File
import java.io.RandomAccessFile
import java.nio.file.Files
import java.nio.file.StandardCopyOption
import java.util.Properties

/**
 * Where the game lives: the game folder and the disc images it is played
 * from (Prefs.gameDirectory, Prefs.discImage, ...), in a file of their own.
 *
 * They used to be keys of the shared preferences, which the launcher's
 * process and the game's (":game") both write. A process writes its whole
 * copy of that file, and a copy read while the other process was writing it,
 * or held from before its write, puts back what it had: on the owner's AYN
 * Thor, a game lost its disc image between two runs and started from a
 * game folder of executables alone ("Could not find zone
 * 'D:\code_post_gfx.ff'", then the title restarting itself without end).
 *
 * Here every change is read, changed and written under a lock on the file
 * that any process takes, and lands by renaming a whole new file over the
 * old: a reader sees the old file or the new one, never half of one, and a
 * change to one entry keeps every other entry as the file has it then, not
 * as some process remembered it.
 */
class InstallPlace(private val file: File) {

    private val lockFile = File(file.path + ".lock")

    /**
     * The entry [key], or "" when it has none. Reads the file each time:
     * another process may have changed it. Under the lock too, so a file
     * being renamed over it is never the one open (Windows, where the tests
     * run, refuses to replace an open file).
     */
    operator fun get(key: String): String = locked { read() }.getProperty(key, "")

    /** Sets [key] to [value] ("" removes it), keeping every other entry as the file has it now. */
    operator fun set(key: String, value: String) = put(mapOf(key to value))

    /** Sets every entry of [entries] at once, as [set] sets one. */
    fun put(entries: Map<String, String>) = change { all ->
        entries.forEach { (key, value) -> if (value.isEmpty()) all.remove(key) else all.setProperty(key, value) }
    }

    /** Whether the file has been written: before that, the entries are still where an older version kept them. */
    fun exists(): Boolean = file.isFile

    /**
     * Writes [entries] (the empty ones left out) when the file does not exist
     * yet, and returns whether it did that: the one-time move of the entries
     * out of the shared preferences. Under the lock, so two processes moving
     * them at once write it once.
     */
    fun createWith(entries: Map<String, String>): Boolean = locked {
        if (file.isFile) return@locked false
        write(Properties().apply { entries.forEach { (key, value) -> if (value.isNotEmpty()) setProperty(key, value) } })
        true
    }

    private fun read(): Properties = Properties().apply {
        try {
            file.inputStream().use { load(it.reader(Charsets.UTF_8)) }
        } catch (_: java.io.FileNotFoundException) {
            // Not written yet: no entries.
        }
    }

    private fun change(edit: (Properties) -> Unit) = locked {
        val entries = read()
        edit(entries)
        write(entries)
    }

    /** A new file beside the old, renamed over it whole. */
    private fun write(entries: Properties) {
        file.parentFile?.mkdirs()
        val fresh = File(file.path + ".new")
        fresh.outputStream().use { out ->
            out.writer(Charsets.UTF_8).let { writer ->
                entries.store(writer, null)
                writer.flush()
            }
            out.fd.sync()
        }
        try {
            Files.move(fresh.toPath(), file.toPath(), StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING)
        } catch (_: java.nio.file.AtomicMoveNotSupportedException) {
            Files.move(fresh.toPath(), file.toPath(), StandardCopyOption.REPLACE_EXISTING)
        }
    }

    /**
     * [work] while holding the lock every process takes to change the file.
     * A process holds a file's lock once: its own threads take turns first.
     */
    private fun <T> locked(work: () -> T): T = synchronized(THREADS) {
        lockFile.parentFile?.mkdirs()
        RandomAccessFile(lockFile, "rw").use { lock ->
            lock.channel.lock().use { work() }
        }
    }

    companion object {
        private val THREADS = Any()

        const val GAME_DIRECTORY = "gameDirectory"
        const val DISC_IMAGE = "discImage"
        const val INSTALL_DISC_IMAGE = "installDiscImage"
        const val CHOSEN_IMAGE = "chosenImage"

        /** The last disc image the game was played from, kept when [DISC_IMAGE] is emptied: where to look for it again. */
        const val LAST_DISC_IMAGE = "lastDiscImage"

        /** The entries moved out of the shared preferences, by the names they had there. */
        val KEYS = listOf(GAME_DIRECTORY, DISC_IMAGE, INSTALL_DISC_IMAGE, CHOSEN_IMAGE)
    }
}
