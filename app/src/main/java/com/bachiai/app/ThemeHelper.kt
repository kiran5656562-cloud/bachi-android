package com.bachiai.app
import android.content.Context
import androidx.appcompat.app.AppCompatDelegate
object ThemeHelper {
    private const val PREFS_NAME = "bachi_prefs"
    private const val KEY_THEME_MODE = "theme_mode"
    const val MODE_SYSTEM = AppCompatDelegate.MODE_NIGHT_FOLLOW_SYSTEM
    const val MODE_LIGHT = AppCompatDelegate.MODE_NIGHT_NO
    const val MODE_DARK = AppCompatDelegate.MODE_NIGHT_YES
    fun getSavedMode(context: Context): Int =
        context.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE).getInt(KEY_THEME_MODE, MODE_SYSTEM)
    fun saveAndApply(context: Context, mode: Int) {
        context.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE).edit().putInt(KEY_THEME_MODE, mode).apply()
        AppCompatDelegate.setDefaultNightMode(mode)
    }
    fun applySavedTheme(context: Context) { AppCompatDelegate.setDefaultNightMode(getSavedMode(context)) }
}
