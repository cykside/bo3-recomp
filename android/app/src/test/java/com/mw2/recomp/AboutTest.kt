package com.mw2.recomp

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test
import org.w3c.dom.Element
import java.io.File
import javax.xml.parsers.DocumentBuilderFactory

/**
 * The About screen's one-line ask for a star on GitHub: in the English text as the READMEs word it, and in all thirteen
 * languages the app is translated into (each with the name GitHub, as a player sees it on the page), with the
 * titles and button the screen shows beside it.
 */
class AboutTest {
    private val locales = listOf("ar", "de", "es", "fr", "in", "it", "ja", "ko", "pl", "pt-rBR", "ru", "tr", "zh-rCN")
    private val names = listOf("about_title", "star_ask", "about_open_github")

    private fun strings(folder: String): Map<String, String> {
        val file = File("src/main/res/$folder/strings.xml")
        val children = DocumentBuilderFactory.newInstance().newDocumentBuilder().parse(file).documentElement.childNodes
        val found = LinkedHashMap<String, String>()
        for (i in 0 until children.length) {
            val element = children.item(i) as? Element ?: continue
            if (element.tagName == "string") found[element.getAttribute("name")] = element.textContent
        }
        return found
    }

    @Test
    fun theEnglishAskIsTheREADMEsSentence() {
        assertEquals("If it runs well for you, a star on GitHub helps others find it.", strings("values")["star_ask"])
    }

    @Test
    fun everyLanguageHasTheAskAndTheScreensOtherTexts() {
        val english = strings("values")
        for (locale in locales) {
            val own = strings("values-$locale")
            for (name in names) {
                val text = own[name]
                assertTrue("values-$locale has no $name", !text.isNullOrBlank())
                assertTrue("values-$locale's $name is the English one", text != english[name])
            }
            assertTrue("values-$locale's ask does not name GitHub", own.getValue("star_ask").contains("GitHub", ignoreCase = true))
        }
    }

    @Test
    fun theAskIsOneSentenceWithoutPlaceholders() {
        for (folder in listOf("values") + locales.map { "values-$it" }) {
            val text = strings(folder).getValue("star_ask")
            assertTrue("$folder: placeholder in the ask", !text.contains('%'))
            assertTrue("$folder: the ask has a line break", !text.contains("\\n") && !text.contains('\n'))
        }
    }

    @Test
    fun theGitHubPageIsTheUpdateRepositorysOrModernWarfare3s() {
        assertEquals("https://github.com/yassinsolim/cod4-recomp", About.repoUrl("yassinsolim/cod4-recomp"))
        assertEquals("https://github.com/yassinsolim/mw3-recomp", About.repoUrl(""))
    }
}
