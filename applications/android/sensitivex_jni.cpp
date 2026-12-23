#include <jni.h>

#include "model/studio_model_document.hpp"

#include <algorithm>
#include <cstddef>
#include <exception>
#include <string>
#include <vector>

namespace {
sx::model::StudioModelDocument g_model;

std::string model_name(const sx::model::StudioHeaderV10& header) {
    const auto end = std::find(header.name.begin(), header.name.end(), '\0');
    return std::string(header.name.begin(), end);
}
} // namespace

extern "C" JNIEXPORT jstring JNICALL
Java_com_sensitivex_app_MainActivity_nativeGetVersion(JNIEnv* env, jclass) {
    return env->NewStringUTF("SensitiveX 0.1.0 · Android native core ready");
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_sensitivex_app_MainActivity_nativeLoadModel(
    JNIEnv* env, jobject, jbyteArray model_bytes) {
    if (model_bytes == nullptr) {
        return env->NewStringUTF("Помилка: не передано дані моделі");
    }

    const jsize length = env->GetArrayLength(model_bytes);
    if (length <= 0) {
        return env->NewStringUTF("Помилка: файл порожній");
    }

    try {
        std::vector<std::byte> bytes(static_cast<std::size_t>(length));
        env->GetByteArrayRegion(model_bytes, 0, length,
            reinterpret_cast<jbyte*>(bytes.data()));
        if (env->ExceptionCheck()) return nullptr;

        const auto result = g_model.load(bytes);
        if (result != sx::model::StudioModelDocumentError::None) {
            const auto message = std::string("Не вдалося прочитати GoldSrc MDL (код ")
                + std::to_string(static_cast<unsigned int>(result)) + ")";
            return env->NewStringUTF(message.c_str());
        }

        const auto* header = g_model.header();
        if (header == nullptr) {
            return env->NewStringUTF("Помилка: заголовок моделі недоступний");
        }

        const auto message = std::string("Модель завантажена · ")
            + model_name(*header)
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
