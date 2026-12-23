#include <jni.h>

extern "C" JNIEXPORT jstring JNICALL
Java_com_sensitivex_app_MainActivity_nativeGetVersion(JNIEnv* env, jclass) {
    return env->NewStringUTF("Android bootstrap ready · SensitiveX 0.1.0");
}
