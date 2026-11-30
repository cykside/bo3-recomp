package com.mw2.recomp

import java.util.Locale
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotEquals
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * What the app writes for programs to read, written the same whatever the
 * phone's language (C0069: on a phone in Arabic the jump tables the build
 * adds said "r = ٣", and XenonRecomp's TOML parser stopped every build with
 * "could not determine value type"). Each writer is run under languages
 * whose numbers are written otherwise: Arabic and Persian with their own
 * digits, Hindi with Devanagari ones, German with a decimal comma.
 */
class MachineTextLocaleTest {
    private val original: Locale = Locale.getDefault()

    private val languages = listOf("ar", "ar-SA", "fa", "hi-IN-u-nu-deva", "de").map { Locale.forLanguageTag(it) }

    @After
    fun restore() = Locale.setDefault(original)

    /** [write]'s text under each of [languages], which must all be [expected]. */
    private fun inEveryLanguage(expected: String, write: () -> String) {
        for (language in languages) {
            Locale.setDefault(language)
            val written = write()
            assertEquals("in $language", expected, written)
            assertTrue("ASCII only in $language: $written", written.all { it.code < 0x80 })
        }
    }

    @Test
    fun theseLanguagesWriteTheirOwnNumbersWhereNoLanguageIsNamed() {
        // The writing before the fix, "r = %d" in the phone's language: the
        // test's languages are ones it fails in, else the tests below say nothing.
        for ((tag, register) in listOf("ar" to "r = ٣", "fa" to "r = ۳", "hi-IN-u-nu-deva" to "r = ३")) {
            Locale.setDefault(Locale.forLanguageTag(tag))
            assertEquals(register, "r = %d".format(3))
        }
        Locale.setDefault(Locale.GERMAN)
        assertNotEquals("26.0", "%.1f".format(26.0))
    }

    @Test
    fun anInTextJumpTableIsWrittenAsTheScriptWritesIt() {
        // tools/intext_switch_tables.py: f"\n{MARK}[[switch]]\nbase = 0x{base:08X}\nr = {register}\n..."
        val expected = "\n# ---- IN-TEXT JUMPTABLE (tools/intext_switch_tables.py) ----\n" +
            "[[switch]]\nbase = 0x8212ABCD\nr = 11\ndefault = 0x8212AC00\nlabels = [\n" +
            "    0x8212AC00,\n    0x8212AC40,\n    0x8212AC7C,\n]\n"
        inEveryLanguage(expected) { InTextTables.switchEntry(0x8212ABCDL, 11, listOf(0x8212AC00L, 0x8212AC40L, 0x8212AC7CL)) }
    }

    @Test
    fun theBuildReportsTimesAreInAsciiDigits() {
        val times = linkedMapOf("executables" to 0L, "prepare" to 300L, "recompile aw" to 123_456L)
        val expected = ", 26.0 s\n" +
            "  executables                     0.0 s\n" +
            "  prepare                         0.3 s\n" +
            "  recompile aw                  123.5 s\n"
        inEveryLanguage(expected) { GameBuild.timesReport(26_000, times) }
    }

    @Test
    fun aStatementsShortHashIsTheSameInEveryLanguage() {
        // printf 'title awmp17\ngenerated-code ab\n' | sha256sum (GameLibraryDescribeTest).
        inEveryLanguage("b573b4e94624") { GameLibrary.shortHash("title awmp17\ngenerated-code ab\n") }
    }
}
