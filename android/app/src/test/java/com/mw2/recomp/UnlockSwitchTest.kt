package com.mw2.recomp

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File

/**
 * Settings, "Unlock everything" (docs/unlocks.md): what a run is given, that
 * every title's run is given it, and that every game's Settings has the
 * switch in every language.
 *
 * The app is built once per game (the flavours) and a run's title is chosen
 * at run time, so "every title" is checked where it is decided: the line
 * that hands the switch to the runtime, and the line that binds the Settings
 * switch, stand directly in their function, under no condition on the title.
 * This source is formatted with four spaces a level, so such a line starts
 * with exactly eight.
 */
class UnlockSwitchTest {

    private val sources = File("src/main/java/com/mw2/recomp")
    private val resources = File("src/main/res")

    /** The one line of [file] that contains [text]. */
    private fun only(file: File, text: String): String {
        val lines = file.readLines().filter { it.contains(text) }
        assertEquals("${file.name}: lines with $text", 1, lines.size)
        return lines.single()
    }

    private fun indent(line: String) = line.length - line.trimStart().length

    @Test
    fun onIsOneAndOffIsZeroAndNeitherIsEmpty() {
        assertEquals(listOf("MW2_UNLOCK_ALL" to "1"), UnlockSwitch.forRun(true))
        // Not "": the runtime reads an unset or empty switch as on (runtime/unlock_switch.h).
        assertEquals(listOf("MW2_UNLOCK_ALL" to "0"), UnlockSwitch.forRun(false))
    }

    @Test
    fun everyTitlesRunIsGivenIt() {
        val activity = File(sources, "GameActivity.kt")
        val line = only(activity, "UnlockSwitch.forRun(")
        assertEquals("under no condition on the title", 8, indent(line))
        assertTrue(line, line.trim().startsWith("UnlockSwitch.forRun(prefs.unlockEverything).forEach"))
        assertTrue(line, line.contains("NativeBridge.nativeSetOption(name, value)"))
        // And nothing else writes the switch its own way.
        val others = sources.listFiles().orEmpty().filter { it.name != "UnlockSwitch.kt" }
            .flatMap { it.readLines() }.filter { it.contains("\"MW2_UNLOCK_ALL\"") }
        assertTrue(others.toString(), others.isEmpty())
    }

    @Test
    fun itIsOnUntilThePlayerTurnsItOff() {
        val prefs = File(sources, "Prefs.kt").readText()
        val getter = Regex("""var unlockEverything: Boolean\s+get\(\) = store\.getBoolean\(KEY_UNLOCK_ALL_ITEMS, (\w+)\)""")
        assertEquals("true", getter.find(prefs)?.groupValues?.get(1))
    }

    @Test
    fun everyGamesSettingsHasTheSwitch() {
        val settings = File(sources, "SettingsActivity.kt")
        val bound = only(settings, "R.id.unlock_everything")
        assertEquals("under no condition on the title", 8, indent(bound))
        assertTrue(bound, bound.contains("prefs.unlockEverything = it"))
        // The tab it is on is every game's too.
        assertEquals(8, indent(only(settings, "tabButtons.add(lastTab)")))
        assertEquals(8, indent(only(settings, "tabPages.add(findViewById(R.id.page_multiplayer))")))

        val layout = File(resources, "layout/activity_settings.xml").readText()
        val group = layout.substringAfter("android:id=\"@+id/unlocks_group\"").substringBefore("</LinearLayout>")
        assertTrue(group.contains("android:id=\"@+id/unlock_everything\""))
        assertFalse("hidden until shown", group.contains("android:visibility"))
        val tab = layout.substringAfter("android:id=\"@+id/tab_multiplayer\"").substringBefore("/>")
        assertFalse("hidden until shown", tab.contains("android:visibility"))
    }

    @Test
    fun theSwitchIsInEveryLanguage() {
        val languages = resources.listFiles { file -> file.name.startsWith("values-") && File(file, "strings.xml").isFile }
            .orEmpty().sortedBy { it.name }
        assertEquals(languages.map { it.name }.toString(), 13, languages.size)
        val english = File(resources, "values/strings.xml").readText()
        for (name in listOf("unlock_all", "unlock_everything_hint", "section_unlocks")) {
            val entry = Regex("""<string name="$name">([^<]+)</string>""")
            val original = entry.find(english)?.groupValues?.get(1)
            assertTrue(name, !original.isNullOrBlank())
            for (language in languages) {
                val text = entry.find(File(language, "strings.xml").readText())?.groupValues?.get(1)
                assertTrue("${language.name}: $name", !text.isNullOrBlank())
                assertFalse("${language.name}: $name is the English", text == original)
            }
        }
    }
}
