#include <jni.h>
#include <cstdint>
#include <cstdio>
#include "bachi/bachi_api.h"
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
} // extern "C"
