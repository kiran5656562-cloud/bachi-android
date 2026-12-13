#include <jni.h>
#include <cstdint>
#include <cstdio>
#include "bachi/bachi_api.h"
#include "bachi/bpe.hpp"
#include "bachi/rnn.hpp"
#include "bachi_transformer.hpp"
#include <algorithm>
#include <memory>
#include <string>
#include <vector>
namespace {
struct BachiRnnSession { bachi::tokenizer::BpeModel tokenizer; bachi::training::TinyRnnModel model; };
struct BachiTransformerSession { bachi::tokenizer::BpeModel tokenizer; bachi::runtime::TransformerSession model; };

std::string from_java_string(JNIEnv* env, jstring value) {
    if (value == nullptr) return {};
    const jsize length = env->GetStringLength(value);
    const jchar* chars = env->GetStringChars(value, nullptr);
    if (chars == nullptr) return {};
    std::string output;
    for (jsize i = 0; i < length; ++i) {
        std::uint32_t cp = chars[i];
        if (cp >= 0xd800U && cp <= 0xdbffU && i + 1 < length &&
            chars[i + 1] >= 0xdc00U && chars[i + 1] <= 0xdfffU) {
            cp = 0x10000U + ((cp - 0xd800U) << 10U) + (chars[++i] - 0xdc00U);
        } else if (cp >= 0xd800U && cp <= 0xdfffU) {
            cp = 0xfffdU;
        }
        if (cp <= 0x7fU) output.push_back(static_cast<char>(cp));
        else if (cp <= 0x7ffU) {
            output.push_back(static_cast<char>(0xc0U | (cp >> 6U)));
            output.push_back(static_cast<char>(0x80U | (cp & 0x3fU)));
        } else if (cp <= 0xffffU) {
            output.push_back(static_cast<char>(0xe0U | (cp >> 12U)));
            output.push_back(static_cast<char>(0x80U | ((cp >> 6U) & 0x3fU)));
            output.push_back(static_cast<char>(0x80U | (cp & 0x3fU)));
        } else {
            output.push_back(static_cast<char>(0xf0U | (cp >> 18U)));
            output.push_back(static_cast<char>(0x80U | ((cp >> 12U) & 0x3fU)));
            output.push_back(static_cast<char>(0x80U | ((cp >> 6U) & 0x3fU)));
            output.push_back(static_cast<char>(0x80U | (cp & 0x3fU)));
        }
    }
    env->ReleaseStringChars(value, chars);
    return output;
}
jstring to_java_string(JNIEnv* env, const std::string& value) {
    std::vector<jchar> output;
    for (std::size_t i = 0; i < value.size();) {
        const auto first = static_cast<unsigned char>(value[i++]);
        std::uint32_t cp = first;
        if ((first & 0xe0U) == 0xc0U && i < value.size()) {
            cp = ((first & 0x1fU) << 6U) | (static_cast<unsigned char>(value[i++]) & 0x3fU);
        } else if ((first & 0xf0U) == 0xe0U && i + 1 < value.size()) {
            const auto second = static_cast<unsigned char>(value[i++]);
            const auto third = static_cast<unsigned char>(value[i++]);
            cp = ((first & 0x0fU) << 12U) |
                 ((second & 0x3fU) << 6U) | (third & 0x3fU);
        } else if ((first & 0xf8U) == 0xf0U && i + 2 < value.size()) {
            const auto second = static_cast<unsigned char>(value[i++]);
            const auto third = static_cast<unsigned char>(value[i++]);
            const auto fourth = static_cast<unsigned char>(value[i++]);
            cp = ((first & 0x07U) << 18U) |
                 ((second & 0x3fU) << 12U) |
                 ((third & 0x3fU) << 6U) | (fourth & 0x3fU);
        }
        if (cp <= 0xffffU) output.push_back(static_cast<jchar>(cp));
        else {
            cp -= 0x10000U;
            output.push_back(static_cast<jchar>(0xd800U + (cp >> 10U)));
            output.push_back(static_cast<jchar>(0xdc00U + (cp & 0x3ffU)));
        }
    }
    return env->NewString(output.data(), static_cast<jsize>(output.size()));
}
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
    const std::string tokenizer_file = from_java_string(env, tokenizer_path);
    const std::string model_file = from_java_string(env, model_path);
    if (tokenizer_file.empty() || model_file.empty()) return 0;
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
    const std::string prompt_text = from_java_string(env, prompt);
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
    return to_java_string(env, suffix);
}

JNIEXPORT jlong JNICALL Java_com_bachiai_app_BachiNativeBridge_nativeLoadTransformer(JNIEnv* env, jobject, jstring tokenizer_path, jstring model_path) {
    if (tokenizer_path == nullptr || model_path == nullptr) return 0;
    const std::string tokenizer_file = from_java_string(env, tokenizer_path);
    const std::string model_file = from_java_string(env, model_path);
    if (tokenizer_file.empty() || model_file.empty()) return 0;
    auto session = std::make_unique<BachiTransformerSession>();
    if (!session->tokenizer.load_vocab(tokenizer_file) ||
        session->tokenizer.vocabulary_size() != 512U ||
        !session->model.load(model_file)) return 0;
    return static_cast<jlong>(reinterpret_cast<uintptr_t>(session.release()));
}
JNIEXPORT void JNICALL Java_com_bachiai_app_BachiNativeBridge_nativeDestroyTransformer(JNIEnv*, jobject, jlong handle) {
    if (handle != 0) delete reinterpret_cast<BachiTransformerSession*>(static_cast<uintptr_t>(handle));
}
JNIEXPORT jstring JNICALL Java_com_bachiai_app_BachiNativeBridge_nativeGenerateTransformer(JNIEnv* env, jobject, jlong handle, jstring prompt, jint max_new_tokens) {
    if (handle == 0 || prompt == nullptr || max_new_tokens < 1 || max_new_tokens > 128) return nullptr;
    const std::string prompt_text = from_java_string(env, prompt);
    if (prompt_text.size() > 16384) return nullptr;
    auto* session = reinterpret_cast<BachiTransformerSession*>(static_cast<uintptr_t>(handle));
    const auto encoded = session->tokenizer.encode(prompt_text);
    if (encoded.empty() || encoded.size() > 4096) return nullptr;
    std::vector<std::uint32_t> generated;
    if (!session->model.generate(encoded, static_cast<std::size_t>(max_new_tokens), generated)) return nullptr;
    std::string suffix;
    if (!session->tokenizer.decode(generated, suffix)) return nullptr;
    return to_java_string(env, suffix);
}
} // extern "C"
