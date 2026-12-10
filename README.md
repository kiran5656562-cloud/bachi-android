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

## Custom offline RNN model (M7 integration)
The chat screen can load a locally trained model without network access:
1. Build a tokenizer and model with the separate `bachi-engine` RNN trainer.
2. In Bachi AI, open the top-right menu and choose **Load offline model**.
3. Select the matching `.bpe` tokenizer file, then its `.brnn` model checkpoint.
4. Once loaded, messages outside the built-in character profile are passed to the local RNN.

The app copies both files into its private app storage and loads them through JNI. The model is not bundled in the APK. The small Elman RNN is an experimental baseline and its response quality depends on the training corpus; it is not comparable to ChatGPT. The hybrid attention architecture is still not trained or connected.
