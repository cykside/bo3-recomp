package com.mw2.recomp

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File
import java.util.concurrent.TimeUnit
import kotlin.concurrent.thread

/**
 * The game folder and the disc image where no process's write can drop the
 * other's: what lost a game its disc image on the owner's AYN Thor,
 * when they were keys of the shared preferences both the launcher and the
 * :game process write whole.
 */
class InstallPlaceTest {
    @get:Rule
    val folder = TemporaryFolder()

    private fun place() = InstallPlace(File(folder.root, "install-place.properties"))

    @Test
    fun aWriteFromAnotherInstanceKeepsTheDiscImage() {
        // Two processes' views of the file, both made before either wrote.
        val launcher = place()
        val game = place()
        launcher[InstallPlace.DISC_IMAGE] = "/storage/emulated/0/Download/game.iso"
        game[InstallPlace.GAME_DIRECTORY] = "/storage/emulated/0/Android/data/com.mw3.recomp/files/game"
        assertEquals("/storage/emulated/0/Download/game.iso", game[InstallPlace.DISC_IMAGE])
        assertEquals("/storage/emulated/0/Download/game.iso", launcher[InstallPlace.DISC_IMAGE])
        assertEquals("/storage/emulated/0/Android/data/com.mw3.recomp/files/game", launcher[InstallPlace.GAME_DIRECTORY])
    }

    @Test
    fun anEmptyValueRemovesOnlyThatEntry() {
        val place = place()
        place.put(mapOf(InstallPlace.DISC_IMAGE to "a.iso", InstallPlace.LAST_DISC_IMAGE to "a.iso"))
        place[InstallPlace.DISC_IMAGE] = ""
        assertEquals("", place[InstallPlace.DISC_IMAGE])
        assertEquals("a.iso", place[InstallPlace.LAST_DISC_IMAGE])
    }

    @Test
    fun theMoveOutOfThePreferencesHappensOnce() {
        val place = place()
        assertFalse(place.exists())
        assertTrue(place.createWith(mapOf(InstallPlace.DISC_IMAGE to "old.iso", InstallPlace.CHOSEN_IMAGE to "")))
        assertTrue(place.exists())
        place[InstallPlace.DISC_IMAGE] = "new.iso"
        // A second process moving them too (it read the preferences before the first moved them) changes nothing.
        assertFalse(place().createWith(mapOf(InstallPlace.DISC_IMAGE to "old.iso")))
        assertEquals("new.iso", place[InstallPlace.DISC_IMAGE])
        assertEquals("", place[InstallPlace.CHOSEN_IMAGE])
    }

    @Test
    fun valuesWithSeparatorsSurvive() {
        val image = "content://com.android.externalstorage.documents/document/primary%3ADownload%2FCoD = MW3: #1.iso"
        place()[InstallPlace.DISC_IMAGE] = image
        assertEquals(image, place()[InstallPlace.DISC_IMAGE])
    }

    @Test
    fun threadsWritingAtOnceLoseNothing() {
        val keys = (0 until 8).map { "key$it" }
        keys.map { key -> thread { repeat(40) { round -> place()[key] = "$key-$round" } } }.forEach { it.join() }
        for (key in keys) assertEquals("$key-39", place()[key])
    }

    @Test
    fun anotherProcessWritingAllTheTimeCannotDropTheDiscImage() {
        val file = File(folder.root, "install-place.properties")
        val java = File(System.getProperty("java.home"), "bin/java").path
        // The :game process, writing its own entry as fast as it can.
        val other = ProcessBuilder(java, "-cp", System.getProperty("java.class.path"), InstallPlaceWriter::class.java.name, file.path, "300")
            .redirectErrorStream(true).start()
        val place = InstallPlace(file)
        var rounds = 0
        while (other.isAlive && rounds < 300) {
            place[InstallPlace.DISC_IMAGE] = "image-$rounds.iso"
            assertEquals("image-$rounds.iso", place[InstallPlace.DISC_IMAGE])
            rounds++
        }
        assertTrue(other.waitFor(60, TimeUnit.SECONDS))
        assertEquals(other.inputStream.bufferedReader().readText(), 0, other.exitValue())
        assertEquals("image-${rounds - 1}.iso", place[InstallPlace.DISC_IMAGE])
        assertEquals("299", place[InstallPlace.GAME_DIRECTORY])
    }
}

/** The other process of [InstallPlaceTest]: sets the game folder entry to 0, 1, ... args[1]-1 in the file args[0]. */
object InstallPlaceWriter {
    @JvmStatic
    fun main(args: Array<String>) {
        val place = InstallPlace(File(args[0]))
        repeat(args[1].toInt()) { place[InstallPlace.GAME_DIRECTORY] = it.toString() }
    }
}
