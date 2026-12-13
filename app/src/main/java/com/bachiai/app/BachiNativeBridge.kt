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
    fun loadTransformer(tokenizerPath: String, modelPath: String): Long {
        if (!ensureLoaded()) return 0L
        return nativeLoadTransformer(tokenizerPath, modelPath)
    }
    fun generateTransformer(handle: Long, prompt: String, maxNewTokens: Int = 48): String? {
        if (!ensureLoaded() || handle == 0L) return null
        return nativeGenerateTransformer(handle, prompt, maxNewTokens)
    }
    fun destroyTransformer(handle: Long) { if (ensureLoaded() && handle != 0L) nativeDestroyTransformer(handle) }
    external fun nativeLoadTransformer(tokenizerPath: String, modelPath: String): Long
    external fun nativeGenerateTransformer(handle: Long, prompt: String, maxNewTokens: Int): String?
    external fun nativeDestroyTransformer(handle: Long)
    fun loadRnnModel(tokenizerPath: String, modelPath: String): Long {
        if (!ensureLoaded()) return 0L
        return nativeLoadRnnModel(tokenizerPath, modelPath)
    }
    fun generateRnn(handle: Long, prompt: String, maxNewTokens: Int = 64): String? {
        if (!ensureLoaded() || handle == 0L) return null
        return nativeGenerateRnn(handle, prompt, maxNewTokens)
    }
    fun destroyRnnModel(handle: Long) { if (ensureLoaded() && handle != 0L) nativeDestroyRnnModel(handle) }
    external fun nativeLoadRnnModel(tokenizerPath: String, modelPath: String): Long
    external fun nativeGenerateRnn(handle: Long, prompt: String, maxNewTokens: Int): String?
    external fun nativeDestroyRnnModel(handle: Long)
    external fun nativePingEngine(handle: Long): String
}
data class EngineDiagnosticReport(
    val libraryAvailable: Boolean,
    val loadError: String?,
    val runtimeInfo: RuntimeInfo?,
    val createdHandleValid: Boolean,
    val pingResult: String
)
