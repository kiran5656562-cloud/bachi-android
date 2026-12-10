package com.bachiai.app
import android.app.Application
class BachiApplication : Application() {
    override fun onCreate() {
        super.onCreate()
        ThemeHelper.applySavedTheme(this)
    }
}
