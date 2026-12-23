#include <jni.h>

#include "model/studio_model_document.hpp"
#include "model/studio_orbit_camera.hpp"
#include "model/studio_software_renderer.hpp"

#include <algorithm>
#include <cstddef>
#include <exception>
#include <mutex>
#include <string>
#include <vector>

namespace {
sx::model::StudioModelDocument g_model;
sx::model::StudioOrbitCameraV10 g_camera;
std::mutex g_model_mutex;

std::string model_name(const sx::model::StudioHeaderV10& header) {
    const auto end = std::find(header.name.begin(), header.name.end(), '\0');
    return std::string(header.name.begin(), end);
}
} // namespace

extern "C" JNIEXPORT jstring JNICALL
Java_com_sensitivex_app_MainActivity_nativeGetVersion(JNIEnv* env, jclass) {
    return env->NewStringUTF("SensitiveX 0.2.0 · GoldSrc software 3D renderer");
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_sensitivex_app_MainActivity_nativeLoadModel(
    JNIEnv* env, jobject, jbyteArray model_bytes) {
    if (model_bytes == nullptr) return env->NewStringUTF("Помилка: не передано дані моделі");
    const jsize length = env->GetArrayLength(model_bytes);
    if (length <= 0) return env->NewStringUTF("Помилка: файл порожній");

    try {
        std::vector<std::byte> bytes(static_cast<std::size_t>(length));
        env->GetByteArrayRegion(model_bytes, 0, length,
            reinterpret_cast<jbyte*>(bytes.data()));
        if (env->ExceptionCheck()) return nullptr;

        std::lock_guard<std::mutex> lock(g_model_mutex);
        const auto result = g_model.load(bytes);
        if (result != sx::model::StudioModelDocumentError::None) {
            const auto message = std::string("Не вдалося прочитати GoldSrc MDL (код ")
                + std::to_string(static_cast<unsigned int>(result)) + ")";
            return env->NewStringUTF(message.c_str());
        }

        const auto* header = g_model.header();
        if (header == nullptr) return env->NewStringUTF("Помилка: заголовок моделі недоступний");
        // Use a generous framing margin so tall player models remain fully visible.\n        const auto frame = g_model.frame_parameters(45.0f, 1.8f);
        if (!frame || !g_camera.frame(*frame))
            return env->NewStringUTF("Модель прочитана, але не вдалося налаштувати камеру");

        const auto message = std::string("Модель завантажена · ") + model_name(*header)
            + "\nВерсія: " + std::to_string(header->version)
            + " · Body parts: " + std::to_string(header->num_body_parts)
            + " · Textures: " + std::to_string(header->num_textures)
            + " · Sequences: " + std::to_string(header->num_sequences);
        return env->NewStringUTF(message.c_str());
    } catch (const std::exception&) {
        return env->NewStringUTF("Помилка пам’яті під час завантаження моделі");
    } catch (...) {
        return env->NewStringUTF("Невідома помилка завантаження моделі");
    }
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_sensitivex_app_MainActivity_nativeRenderModel(
    JNIEnv* env, jobject, jint width, jint height) {
    if (width <= 0 || height <= 0 || width > 1024 || height > 1024) return nullptr;
    try {
        std::lock_guard<std::mutex> lock(g_model_mutex);
        if (!g_model.is_loaded()) return nullptr;
        const auto rendered = sx::model::render_studio_model_software_v10(
            g_model, g_camera, static_cast<std::uint32_t>(width),
            static_cast<std::uint32_t>(height));
        if (!rendered) return nullptr;

        const jsize count = static_cast<jsize>(rendered.frame.width * rendered.frame.height);
        jintArray output = env->NewIntArray(count);
        if (output == nullptr) return nullptr;
        std::vector<jint> pixels(static_cast<std::size_t>(count));
        for (jsize i = 0; i < count; ++i) {
            const auto offset = static_cast<std::size_t>(i) * 4;
            const jint r = rendered.frame.rgba[offset];
            const jint g = rendered.frame.rgba[offset + 1];
            const jint b = rendered.frame.rgba[offset + 2];
            const jint a = rendered.frame.rgba[offset + 3];
            pixels[static_cast<std::size_t>(i)] = (a << 24) | (r << 16) | (g << 8) | b;
        }
        env->SetIntArrayRegion(output, 0, count, pixels.data());
        return output;
    } catch (...) {
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_sensitivex_app_MainActivity_nativeOrbit(
    JNIEnv*, jobject, jfloat yaw_delta, jfloat pitch_delta) {
    std::lock_guard<std::mutex> lock(g_model_mutex);
    g_camera.orbit(yaw_delta, pitch_delta);
}

extern "C" JNIEXPORT void JNICALL
Java_com_sensitivex_app_MainActivity_nativeZoom(
    JNIEnv*, jobject, jfloat factor) {
    std::lock_guard<std::mutex> lock(g_model_mutex);
    g_camera.zoom(factor);
}
