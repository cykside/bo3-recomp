package com.mw2.recomp

import android.app.Activity
import android.content.Intent
import android.net.Uri
import androidx.appcompat.app.AlertDialog

/**
 * The About screen, opened by a tap on the version line at the foot of the launcher: that this is an unofficial
 * project, one plain sentence asking for a star on the game's GitHub page (asked, never required: nothing in the app
 * depends on it), and the way to the page and to the Discord server.
 */
object About {
    /** The game's page on GitHub: the repository its updates come from, Modern Warfare 3's where an app has none. */
    fun repoUrl(updateRepo: String): String = "https://github.com/${updateRepo.ifEmpty { "yassinsolim/mw3-recomp" }}"

    fun show(activity: Activity) {
        val page = Uri.parse(repoUrl(BuildConfig.UPDATE_REPO))
        AlertDialog.Builder(activity)
            .setTitle(R.string.about_title)
            .setMessage(activity.getString(R.string.disclaimer) + "\n\n" + activity.getString(R.string.star_ask))
            .setPositiveButton(R.string.about_open_github) { _, _ ->
                try {
                    activity.startActivity(Intent(Intent.ACTION_VIEW, page))
                } catch (_: Exception) {
                    // No browser on this device: nothing to open the page in.
                }
            }
            .setNeutralButton(R.string.entry_discord) { _, _ -> Discord.open(activity) }
            .setNegativeButton(R.string.close, null)
            .show()
    }
}
