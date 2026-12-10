package com.bachiai.app
import android.os.Bundle
import android.widget.RadioButton
import android.widget.RadioGroup
import android.widget.TextView
import androidx.activity.enableEdgeToEdge
import androidx.appcompat.app.AppCompatActivity
import androidx.core.view.ViewCompat
import androidx.core.view.WindowInsetsCompat
import com.google.android.material.appbar.MaterialToolbar
import com.google.android.material.button.MaterialButton
class SettingsActivity : AppCompatActivity() {
    private val nativeBridge = BachiNativeBridge()
    private lateinit var textDiagnostics: TextView
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContentView(R.layout.activity_settings)
        val root = findViewById<android.view.View>(R.id.rootSettingsLayout)
        val toolbar = findViewById<MaterialToolbar>(R.id.settingsToolbar)
        val radioGroup = findViewById<RadioGroup>(R.id.radioThemeGroup)
        val radioSystem = findViewById<RadioButton>(R.id.radioThemeSystem)
        val radioLight = findViewById<RadioButton>(R.id.radioThemeLight)
        val radioDark = findViewById<RadioButton>(R.id.radioThemeDark)
        val buttonRecheck = findViewById<MaterialButton>(R.id.buttonRecheckEngine)
        textDiagnostics = findViewById(R.id.textDiagnosticsOutput)
        ViewCompat.setOnApplyWindowInsetsListener(root) { view, windowInsets ->
            val sysBars = windowInsets.getInsets(WindowInsetsCompat.Type.systemBars())
            view.setPadding(sysBars.left, sysBars.top, sysBars.right, sysBars.bottom)
            windowInsets
        }
        toolbar.setNavigationOnClickListener { onBackPressedDispatcher.onBackPressed() }
        when (ThemeHelper.getSavedMode(this)) {
            ThemeHelper.MODE_LIGHT -> radioLight.isChecked = true
            ThemeHelper.MODE_DARK -> radioDark.isChecked = true
            else -> radioSystem.isChecked = true
        }
        radioGroup.setOnCheckedChangeListener { _, checkedId ->
            val mode = when (checkedId) {
                R.id.radioThemeLight -> ThemeHelper.MODE_LIGHT
                R.id.radioThemeDark -> ThemeHelper.MODE_DARK
                else -> ThemeHelper.MODE_SYSTEM
            }
            if (mode != ThemeHelper.getSavedMode(this)) ThemeHelper.saveAndApply(this, mode)
        }
        buttonRecheck.setOnClickListener { refreshDiagnostics() }
        refreshDiagnostics()
    }
    private fun refreshDiagnostics() {
        val report = nativeBridge.runDiagnosticProbe()
        val info = report.runtimeInfo
        val formatted = buildString {
            appendLine("Library Loaded : ${report.libraryAvailable}")
            if (report.loadError != null) appendLine("Load Error     : ${report.loadError}")
            appendLine("Instance Valid : ${report.createdHandleValid}")
            appendLine("Ping Output    : ${report.pingResult}")
            if (info != null) {
                appendLine("Engine Version : ${info.engineVersion}")
                appendLine("ABI Version    : ${info.abiVersion}")
                appendLine("Architecture   : ${if (info.isArm64) "ARM64" else "Non-ARM64"}")
                appendLine("OS Page Size   : ${info.pageSizeBytes} bytes")
                appendLine("CPU Cores      : ${info.cpuCoresOnline}")
                appendLine("NEON           : ${info.hasNeon}")
                appendLine("ARMv8.2 SDOT   : ${info.hasSdot}")
            } else appendLine("Runtime Info   : unavailable")
        }.trimEnd()
        textDiagnostics.text = formatted
    }
}
