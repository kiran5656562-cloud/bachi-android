package com.bachiai.app
class BachiNativeBridge {
    companion object {
        @Volatile private var loadAttempted = false
        @Volatile private var libraryLoaded = false
        @Volatile var loadErrorMessage: String? = null
            private set
        @Synchronized fun ensureLoaded(): Boolean {
            if (loadAttempted) return libraryLoaded
            loadAttempted = true
            return try {
                System.loadLibrary("bachi_engine")
                System.loadLibrary("bachi_jni")
                libraryLoaded = true
                loadErrorMessage = null
                true
            } catch (err: UnsatisfiedLinkError) {
                libraryLoaded = false
                loadErrorMessage = err.message ?: "UnsatisfiedLinkError"
                false
            }
        }
    }
    fun isAvailable(): Boolean = ensureLoaded()
    fun runDiagnosticProbe(): EngineDiagnosticReport {
        if (!ensureLoaded()) return EngineDiagnosticReport(false, loadErrorMessage, null, false, "Unavailable (native library failed to load)")
        val info = nativeGetRuntimeInfo()
        val handle = nativeCreateEngine()
        return try {
            val valid = handle != 0L
            val ping = if (valid) nativePingEngine(handle) else "bachi_engine_create returned null"
            EngineDiagnosticReport(true, null, info, valid, ping)
        } finally {
            if (handle != 0L) nativeDestroyEngine(handle)
        }
    }
    external fun nativeGetRuntimeInfo(): RuntimeInfo?
    external fun nativeCreateEngine(): Long
    external fun nativeDestroyEngine(handle: Long)
    external fun nativePingEngine(handle: Long): String
}
data class EngineDiagnosticReport(
    val libraryAvailable: Boolean,
    val loadError: String?,
    val runtimeInfo: RuntimeInfo?,
    val createdHandleValid: Boolean,
    val pingResult: String
)
