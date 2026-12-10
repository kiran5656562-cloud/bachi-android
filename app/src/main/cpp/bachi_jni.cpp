#include <jni.h>
#include <cstdint>
#include <cstdio>
#include "bachi/bachi_api.h"
#include "bachi/bpe.hpp"
#include "bachi/rnn.hpp"
#include <algorithm>
#include <memory>
#include <string>
#include <vector>
namespace {
struct BachiRnnSession { bachi::tokenizer::BpeModel tokenizer; bachi::training::TinyRnnModel model; };
}

extern "C" {
JNIEXPORT jobject JNICALL Java_com_bachiai_app_BachiNativeBridge_nativeGetRuntimeInfo(JNIEnv* env, jobject) {
    BachiRuntimeInfo info{};
    if (bachi_get_runtime_info(&info) != BACHI_OK) return nullptr;
    jclass cls = env->FindClass("com/bachiai/app/RuntimeInfo");
    if (cls == nullptr) return nullptr;
    jmethodID ctor = env->GetMethodID(cls, "<init>", "(IIIZZZLjava/lang/String;)V");
    if (ctor == nullptr) { env->DeleteLocalRef(cls); return nullptr; }
    jstring version_str = env->NewStringUTF(info.engine_version);
    if (version_str == nullptr) { env->DeleteLocalRef(cls); return nullptr; }
    jobject obj = env->NewObject(cls, ctor,
        static_cast<jint>(info.abi_version), static_cast<jint>(info.page_size_bytes),
        static_cast<jint>(info.cpu_cores_online),
        static_cast<jboolean>(info.is_arm64 != 0 ? JNI_TRUE : JNI_FALSE),
        static_cast<jboolean>(info.has_neon != 0 ? JNI_TRUE : JNI_FALSE),
        static_cast<jboolean>(info.has_sdot != 0 ? JNI_TRUE : JNI_FALSE), version_str);
    env->DeleteLocalRef(version_str);
    env->DeleteLocalRef(cls);
    return obj;
}
JNIEXPORT jlong JNICALL Java_com_bachiai_app_BachiNativeBridge_nativeCreateEngine(JNIEnv*, jobject) {
    bachi_engine_t* engine = bachi_engine_create();
    return static_cast<jlong>(reinterpret_cast<uintptr_t>(engine));
}
JNIEXPORT void JNICALL Java_com_bachiai_app_BachiNativeBridge_nativeDestroyEngine(JNIEnv*, jobject, jlong handle) {
    if (handle != 0) {
        auto* engine = reinterpret_cast<bachi_engine_t*>(static_cast<uintptr_t>(handle));
        bachi_engine_destroy(engine);
    }
}
JNIEXPORT jstring JNICALL Java_com_bachiai_app_BachiNativeBridge_nativePingEngine(JNIEnv* env, jobject, jlong handle) {
    if (handle == 0) return env->NewStringUTF("Engine handle is null (not created)");
    const auto* engine = reinterpret_cast<const bachi_engine_t*>(static_cast<uintptr_t>(handle));
    char buf[256]{};
    int status = bachi_engine_ping(engine, buf, sizeof(buf));
    if (status != BACHI_OK) {
        char err_buf[64]{};
        std::snprintf(err_buf, sizeof(err_buf), "bachi_engine_ping error: %d", status);
        return env->NewStringUTF(err_buf);
    }
    return env->NewStringUTF(buf);
}

JNIEXPORT jlong JNICALL Java_com_bachiai_app_BachiNativeBridge_nativeLoadRnnModel(JNIEnv* env, jobject, jstring tokenizer_path, jstring model_path) {
    if (tokenizer_path == nullptr || model_path == nullptr) return 0;
    const char* tokenizer_chars = env->GetStringUTFChars(tokenizer_path, nullptr);
    if (tokenizer_chars == nullptr) return 0;
    const std::string tokenizer_file(tokenizer_chars);
    env->ReleaseStringUTFChars(tokenizer_path, tokenizer_chars);
    const char* model_chars = env->GetStringUTFChars(model_path, nullptr);
    if (model_chars == nullptr) return 0;
    const std::string model_file(model_chars);
    env->ReleaseStringUTFChars(model_path, model_chars);
    auto session = std::make_unique<BachiRnnSession>();
    if (!session->tokenizer.load_vocab(tokenizer_file) ||
        !session->model.load_weights(model_file) ||
        session->tokenizer.vocabulary_size() != session->model.vocabulary_size()) return 0;
    return static_cast<jlong>(reinterpret_cast<uintptr_t>(session.release()));
}
JNIEXPORT void JNICALL Java_com_bachiai_app_BachiNativeBridge_nativeDestroyRnnModel(JNIEnv*, jobject, jlong handle) {
    if (handle != 0) delete reinterpret_cast<BachiRnnSession*>(static_cast<uintptr_t>(handle));
}
JNIEXPORT jstring JNICALL Java_com_bachiai_app_BachiNativeBridge_nativeGenerateRnn(JNIEnv* env, jobject, jlong handle, jstring prompt, jint max_new_tokens) {
    if (handle == 0 || prompt == nullptr || max_new_tokens < 1 || max_new_tokens > 128) return nullptr;
    const char* prompt_chars = env->GetStringUTFChars(prompt, nullptr);
    if (prompt_chars == nullptr) return nullptr;
    const std::string prompt_text(prompt_chars);
    env->ReleaseStringUTFChars(prompt, prompt_chars);
    if (prompt_text.size() > 16384) return nullptr;
    auto* session = reinterpret_cast<BachiRnnSession*>(static_cast<uintptr_t>(handle));
    const auto encoded = session->tokenizer.encode(prompt_text);
    if (encoded.empty() || encoded.size() > 4096) return nullptr;
    std::vector<std::size_t> context(encoded.begin(), encoded.end());
    std::vector<bachi::tokenizer::TokenId> generated;
    generated.reserve(static_cast<std::size_t>(max_new_tokens));
    for (jint i = 0; i < max_new_tokens; ++i) {
        std::vector<float> logits;
        if (!session->model.predict_next(context, logits) || logits.empty()) return nullptr;
        const auto best = std::max_element(logits.begin(), logits.end());
        const auto id = static_cast<std::size_t>(std::distance(logits.begin(), best));
        if (id >= session->model.vocabulary_size()) return nullptr;
        context.push_back(id);
        generated.push_back(static_cast<bachi::tokenizer::TokenId>(id));
    }
    std::string suffix;
    if (!session->tokenizer.decode(generated, suffix)) return nullptr;
    const std::string result = prompt_text + suffix;
    return env->NewStringUTF(result.c_str());
}
} // extern "C"
