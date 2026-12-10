# Bachi AI (Android)

Standalone offline Android chatbot application for ARM64 Android 16 devices (targeting Redmi A4 5G).

## Milestone M2 Scope
- Clean Material 3 Day/Night chat interface (`com.bachiai.app`).
- Settings & Native Engine Diagnostics screen.
- JNI integration against `kiran5656562-cloud/bachi-engine` C ABI (`bachi_api.h`).
- 16 KB ELF-aligned `arm64-v8a` APK built reproducibly via GitHub Actions.
- Zero `INTERNET` permission—runs completely offline after installation.

**Milestone M2 is the UI + native JNI shell. No neural network, tokenizer, or language model is loaded yet.**
