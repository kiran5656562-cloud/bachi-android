# Bachi AI (Android)

Standalone offline Android application for ARM64 Android 16 devices, targeting the Redmi A4 5G.

## Current app capabilities
- Material 3 day/night chat interface (`com.bachiai.app`).
- Settings and native engine diagnostics.
- JNI integration with `kiran5656562-cloud/bachi-engine` C ABI.
- 16 KB ELF-aligned `arm64-v8a` APK built through GitHub Actions.
- No `INTERNET` permission; built-in features run offline.
- Built-in Bachi character profile: name, favourites, Buri Buri School, Monu, and the two-question study response.

## Important model status
The character profile is a small deterministic rule-based layer, not neural-network inference. Questions outside its built-in profile still show the engine status notice until the custom trained language model is connected. The custom tokenizer, tensor operations, training baseline, and inference work live in the separate engine repository.

## Build
GitHub Actions checks Kotlin unit tests, assembles the debug APK, and verifies 16 KB native ELF alignment.
