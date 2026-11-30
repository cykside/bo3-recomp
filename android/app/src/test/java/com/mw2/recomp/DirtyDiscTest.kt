package com.mw2.recomp

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File
import javax.xml.parsers.DocumentBuilderFactory

/**
 * The game's own disc read error told on the launcher (DirtyDisc): which run
 * of game.log reported one, and the message in every language the app has.
 */
class DirtyDiscTest {

    private fun run(pid: Int, vararg lines: String) = "\n===== new run, pid $pid =====\n" + lines.joinToString("\n") + "\n"

    @Test
    fun theNewestRunThatReportedADirtyDiscIsFound() {
        val log = run(4100, "[i] gpu: started") +
            run(5321, "[w] file not found: D:\\zone\\english\\so_survival_mp_dome.ff", "[E] the title reported a dirty disc and asked for the error UI", "[i] exiting")
        assertEquals(5321, DirtyDisc.reportedBy(log))
    }

    @Test
    fun aLineWithTheRunsSecondsInFrontIsFoundToo() {
        // MW2_LOG_TIME puts the seconds before the level.
        assertEquals(77, DirtyDisc.reportedBy(run(77, "   12.345 [E] the title reported a dirty disc and asked for the error UI")))
    }

    @Test
    fun anEarlierRunsDirtyDiscIsNotTheNewestRuns() {
        val log = run(10, "[E] the title reported a dirty disc and asked for the error UI") + run(11, "[i] exiting: the run deadline was reached")
        assertNull(DirtyDisc.reportedBy(log))
    }

    @Test
    fun noRunNoDirtyDisc() {
        assertNull(DirtyDisc.reportedBy(""))
        assertNull(DirtyDisc.reportedBy("[E] the title reported a dirty disc"))
        assertNull(DirtyDisc.reportedBy(run(12, "[E] a fault")))
    }

    @Test
    fun onlyImagesAllFoundTheSupportedDiscAreVerified() {
        val same = DirtyDisc.Image("mw3.iso", 8_738_846_720L, DiscHash.Verdict.SAME)
        val differs = DirtyDisc.Image("install.iso", 8_738_846_720L, DiscHash.Verdict.DIFFERS)
        val unread = DirtyDisc.Image("trimmed.iso", 7_000_000_000L, null)
        assertTrue(DirtyDisc.imagesVerified(listOf(same)))
        assertFalse(DirtyDisc.imagesVerified(listOf(same, differs)))
        assertFalse(DirtyDisc.imagesVerified(listOf(same, unread)))
        // Files copied into the app: no image to vouch for.
        assertFalse(DirtyDisc.imagesVerified(emptyList()))
    }

    @Test
    fun theMessageIsInEveryLanguage() {
        val names = listOf(
            "dirty_disc_title", "dirty_disc_message", "dirty_disc_expected", "dirty_disc_your_file", "dirty_disc_differs",
            "dirty_disc_message_same", "disc_check_title", "disc_check_size", "disc_check_cut", "disc_check_checked",
            "disc_check_use", "disc_check_hashing", "disc_check_same", "disc_check_differs",
        )
        val folders = File("src/main/res").listFiles { file -> file.name == "values" || file.name.startsWith("values-") }.orEmpty()
            .filter { File(it, "strings.xml").isFile }
        assertEquals("English and the thirteen translations", 14, folders.size)
        for (folder in folders) {
            val document = DocumentBuilderFactory.newInstance().newDocumentBuilder().parse(File(folder, "strings.xml"))
            val strings = document.getElementsByTagName("string")
            val present = (0 until strings.length).map { strings.item(it).attributes.getNamedItem("name").nodeValue }.toSet()
            val missing = names - present
            assertTrue("${folder.name} lacks $missing", missing.isEmpty())
        }
    }
}
