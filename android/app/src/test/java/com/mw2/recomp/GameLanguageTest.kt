package com.mw2.recomp

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File
import java.util.Locale

/** GameLanguage.console: the phone's language as the dashboard's language and locale. */
class GameLanguageTest {
    @get:Rule
    val temporary = TemporaryFolder()

    private fun console(tag: String) = GameLanguage.console(Locale.forLanguageTag(tag))

    @Test
    fun theDiscsLanguages() {
        assertEquals(1 to 36, console("en-US"))
        assertEquals(1 to 35, console("en-GB"))
        assertEquals(3 to 13, console("de-DE"))
        assertEquals(3 to 2, console("de-AT"))
        assertEquals(4 to 12, console("fr-FR"))
        assertEquals(4 to 5, console("fr-CA"))
        assertEquals(6 to 19, console("it-IT"))
        assertEquals(9 to 4, console("pt-BR"))
        assertEquals(9 to 27, console("pt-PT"))
        assertEquals(11 to 26, console("pl-PL"))
        assertEquals(12 to 37, console("ru-RU"))
    }

    /** The title takes Spanish with a locale of the Americas for the Americas' Spanish (docs/languages.md). */
    @Test
    fun spanishOfSpainAndOfTheAmericas() {
        assertEquals(5 to 31, console("es-ES"))
        assertEquals(5 to 22, console("es-MX"))
        assertEquals(5 to 40, console("es-AR"))
        assertEquals(5 to 22, console("es-419"))
        assertEquals(5 to 22, console("es-PE"))
    }

    @Test
    fun aLanguageTheDiscHasNotIsEnglish() {
        for (tag in listOf("ja-JP", "ko-KR", "zh-CN", "ar-SA", "tr-TR", "in-ID", "nl-NL")) {
            assertEquals(tag, 1 to 36, console(tag))
        }
    }

    @Test
    fun aRussianWithoutACountryIsInTheUnitedStates() {
        assertEquals(12 to 36, console("ru"))
    }

    /** Advanced Warfare's voice language: Spain's and the Americas' Spanish by their locales. */
    @Test
    fun advancedWarfaresVoiceLanguages() {
        assertEquals(5 to 31, GameLanguage.forAw("es-ES"))
        assertEquals(5 to 22, GameLanguage.forAw("es-419"))
        assertEquals(4 to 12, GameLanguage.forAw("fr-FR"))
        assertEquals(3 to 13, GameLanguage.forAw("de-DE"))
        assertEquals(6 to 19, GameLanguage.forAw("it-IT"))
        assertEquals(9 to 4, GameLanguage.forAw("pt-BR"))
        assertEquals(11 to 26, GameLanguage.forAw("pl-PL"))
        assertEquals(12 to 37, GameLanguage.forAw("ru-RU"))
        for (voice in GameLanguage.awVoices) assertNotEquals(voice, 1, GameLanguage.forAw(voice)?.first)
    }

    /** Nothing chosen, or a tag that is not one of the voices (a setting from another version), is the game's English. */
    @Test
    fun noVoiceLanguageIsEnglish() {
        for (voice in listOf("", "en-US", "ja-JP", "es", "garbage")) assertNull(voice, GameLanguage.forAw(voice))
    }

    /**
     * A game copied in before the installer took the language folders: the
     * chosen voice's folder is copied from the install disc, and only when it
     * is not there; the install disc's names (docs/languages.md).
     */
    @Test
    fun aVoiceLanguagesFolderMissingFromACopiedGame() {
        val game = temporary.newFolder("game")
        File(game, "english").mkdirs()
        File(game, "english/eng_code_post_gfx.ff").writeText("")
        for (voice in GameLanguage.awVoices) assertTrue(voice, GameLanguage.missingFolder(game.path, "", voice))

        val names = mapOf(
            "es-ES" to "spanish/spa", "es-419" to "spanishna/sna", "fr-FR" to "french/fra", "de-DE" to "german/deu",
            "it-IT" to "italian/ita", "pt-BR" to "portuguese/por", "pl-PL" to "polish/pol", "ru-RU" to "russian/rus",
        )
        assertEquals(GameLanguage.awVoices.toSet(), names.keys)
        for ((voice, name) in names) {
            File(game, name).parentFile!!.mkdirs()
            File(game, "${name}_code_post_gfx.ff").writeText("")
            assertFalse(voice, GameLanguage.missingFolder(game.path, "", voice))
        }
    }

    /** Nothing to copy: the game's own English, no game folder yet, or a game played from the install disc's image, which has them. */
    @Test
    fun noFolderToCopy() {
        val game = temporary.newFolder("game")
        for (voice in listOf("", "en-US", "garbage")) assertFalse(voice, GameLanguage.missingFolder(game.path, "", voice))
        assertFalse(GameLanguage.missingFolder("", "", "es-ES"))
        assertFalse(GameLanguage.missingFolder(game.path, "/sdcard/Download/aw-install.iso", "es-ES"))
        assertFalse(GameLanguage.missingFolder(game.path, "content://images/aw-install.iso", "es-ES"))
    }
}
