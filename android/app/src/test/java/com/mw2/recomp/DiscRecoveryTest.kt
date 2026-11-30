package com.mw2.recomp

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File
import java.io.RandomAccessFile

class DiscRecoveryTest {
    @get:Rule
    val folder = TemporaryFolder()

    /** A file of [size] bytes that takes no room (sparse where the file system can). */
    private fun file(parent: File, name: String, size: Long) = File(parent, name).also { file ->
        file.parentFile.mkdirs()
        RandomAccessFile(file, "rw").use { it.setLength(size) }
    }

    @Test
    fun aGameFolderOfExecutablesAloneHoldsNoGame() {
        // The owner's game folder: the two executables, 10 MB.
        val game = folder.newFolder("game")
        file(game, "default.xex", 5_562_368)
        file(game, "default_mp.xex", 5_406_720)
        assertFalse(DiscRecovery.holdsGame(game))
        assertTrue(DiscRecovery.needed(game.path, ""))
        // With its image set, nothing is missing.
        assertFalse(DiscRecovery.needed(game.path, "/storage/emulated/0/Download/game.iso"))
    }

    @Test
    fun aCopiedGameHoldsTheGame() {
        val game = folder.newFolder("game")
        file(game, "default.xex", 5_562_368)
        file(game, "zone/english/code_post_gfx.ff", 300_000_000)
        file(game, "zone/english/common.ff", 300_000_000)
        assertTrue(DiscRecovery.holdsGame(game))
        assertFalse(DiscRecovery.needed(game.path, ""))
    }

    @Test
    fun aTitleUpdatesFilesBesideTheExecutablesAreNoGame() {
        // Modern Warfare 2's title update 6 lays its few fastfiles beside the executables of a game played from its image.
        val game = folder.newFolder("game")
        file(game, "default.xex", 6_000_000)
        file(game, "default_mp.xex", 6_000_000)
        file(game, "patch_mp.ff", 40_000_000)
        assertFalse(DiscRecovery.holdsGame(game))
    }

    @Test
    fun noGameFolderNeedsNothing() {
        assertFalse(DiscRecovery.needed("", ""))
        assertFalse(DiscRecovery.needed(File(folder.root, "missing").path, ""))
    }

    @Test
    fun theImagePlayedBeforeComesFirstAndEachOnce() {
        assertEquals(
            listOf("/sdcard/Download/game.iso", "/sdcard/ROMs/game.iso", "/sdcard/Download/other.iso"),
            DiscRecovery.order(
                listOf("/sdcard/Download/game.iso", "", "/sdcard/ROMs/game.iso"),
                listOf("/sdcard/Download/other.iso", "/sdcard/Download/game.iso"),
            ),
        )
    }
}
