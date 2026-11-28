package com.mw2.recomp

import java.io.File
import java.util.Locale

/**
 * The language the game is told the console is set to
 * (runtime/kernel/misc.cpp, kernel::ConsoleLanguage; docs/languages.md).
 *
 * Black Ops III's disc, title update and packs hold the text and voices of
 * several languages, and the title picks one by the dashboard's language
 * and, for Spanish, its locale: English, French, German, Italian, Spanish of
 * Spain or of the Americas, Brazilian Portuguese, Polish and Russian. It
 * follows the phone's language.
 *
 * Advanced Warfare's discs have its story films, menus and squad chatter in
 * those languages and the levels' text and radio in English alone: the
 * player chooses a voice language in Settings (Prefs.voiceLanguage), and the
 * runtime answers what that language has not with English's
 * (runtime/kernel/files.cpp, LanguageName). Unchosen it is English.
 *
 * The other games' discs are of one language each, so they are told
 * English, as before, whatever the phone says.
 */
object GameLanguage {
    /** The console's XC_LANGUAGE_* for a phone language the Black Ops III disc has. */
    private val languages = mapOf(
        "en" to 1, "de" to 3, "fr" to 4, "es" to 5, "it" to 6, "pt" to 9, "pl" to 11, "ru" to 12,
    )

    /** XC_LOCALE_* by its position: 1 is Australia, 36 the United States. */
    private val locales = listOf(
        "", "AU", "AT", "BE", "BR", "CA", "CL", "CN", "CO", "CZ", "DK", "FI", "FR", "DE", "GR", "HK", "HU", "IN",
        "IE", "IT", "JP", "KR", "MX", "NL", "NZ", "NO", "PL", "PT", "SG", "SK", "ZA", "ES", "SE", "CH", "TW", "GB",
        "US", "RU", "", "TR", "AR", "SA", "IL", "AE",
    )

    private const val ENGLISH = 1
    private const val UNITED_STATES = 36
    private const val MEXICO = 22

    /**
     * Advanced Warfare's voice languages, as language tags: the install disc's
     * language folders whose story films were heard in that language
     * (docs/languages.md). Each is named in its own language in Settings.
     */
    val awVoices = listOf("es-ES", "es-419", "fr-FR", "de-DE", "it-IT", "pt-BR", "pl-PL", "ru-RU")

    /**
     * The install disc's folder of each of [awVoices] and the start of its
     * files' names: the title offers a language whose code_post_gfx is there
     * (runtime/kernel/files.cpp, LanguageName). Told Spanish with Mexico's
     * locale (es-419) the title still reads `spanish\` and not `spanishna\`
     * (seen on Windows, docs/languages.md).
     */
    private val awFolders = mapOf(
        "es-ES" to ("spanish" to "spa"), "es-419" to ("spanish" to "spa"), "fr-FR" to ("french" to "fra"),
        "de-DE" to ("german" to "deu"), "it-IT" to ("italian" to "ita"), "pt-BR" to ("portuguese" to "por"),
        "pl-PL" to ("polish" to "pol"), "ru-RU" to ("russian" to "rus"),
    )

    /**
     * Whether the voice language [voice] needs its folder copied from the
     * install disc into [gameDirectory] first: a game copied in by an
     * installer older than the setting has no language folders, and the
     * title would stay English. A game played from the install disc's image
     * [installDisc] (Prefs.installDiscImage) reads them out of it.
     */
    fun missingFolder(gameDirectory: String, installDisc: String, voice: String): Boolean {
        val (folder, prefix) = awFolders[voice] ?: return false
        if (gameDirectory.isEmpty() || installDisc.isNotEmpty()) return false
        return !File(File(gameDirectory, folder), "${prefix}_code_post_gfx.ff").isFile
    }

    /** XC_LANGUAGE_* and XC_LOCALE_* for [locale]; English and the United States for a language the disc has not. */
    fun console(locale: Locale): Pair<Int, Int> {
        val language = languages[locale.language] ?: return ENGLISH to UNITED_STATES
        val country = locale.country.uppercase(Locale.ROOT)
        val place = locales.indexOf(country).takeIf { country.isNotEmpty() && it > 0 }
        // Latin American Spanish (es-419) and Spanish of a country the console
        // has no locale for are the Americas' Spanish, which the title chooses
        // by a locale of the Americas.
        return language to (place ?: if (locale.language == "es" && country != "ES") MEXICO else UNITED_STATES)
    }

    /**
     * What the runtime is told for this app's game, or null to leave it English:
     * the phone's language for Black Ops III, the chosen [voice] (a tag of
     * [awVoices]; anything else is the game's own) for Advanced Warfare.
     */
    fun forThisGame(locale: Locale = Locale.getDefault(), voice: String = ""): Pair<Int, Int>? = when {
        Title.isBo3 -> console(locale)
        Title.isAw -> forAw(voice)
        else -> null
    }

    /** Advanced Warfare's console language and locale for the voice language [voice], or null for English. */
    fun forAw(voice: String): Pair<Int, Int>? =
        if (voice in awVoices) console(Locale.forLanguageTag(voice)) else null

    /** [voice]'s name in its own language, as Settings lists it. */
    fun nativeName(voice: String): String {
        val locale = Locale.forLanguageTag(voice)
        val name = locale.getDisplayLanguage(locale).replaceFirstChar { it.titlecase(locale) }
        val place = if (locale.country.isEmpty()) "" else locale.getDisplayCountry(locale)
        return if (place.isEmpty()) name else "$name ($place)"
    }
}
