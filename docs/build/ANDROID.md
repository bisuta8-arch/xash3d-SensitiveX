# Android Build Guide

SensitiveX Android is packaged as a native Android application with a Java activity and a C++20 core built through the Android NDK and CMake.

## Requirements

- JDK 17
- Android SDK Platform 35
- Android Build Tools 35.0.0
- Android NDK 27.2.12479018
- Gradle 8.9
- CMake 3.25 or newer

## Build a debug APK

From the repository root:

```sh
cd android
gradle --no-daemon :app:assembleDebug
```

The APK is written to:

```
android/app/build/outputs/apk/debug/app-debug.apk
```

Install on a connected Android device with:

```sh
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

The initial application is a bootstrap shell that verifies the Java-to-native JNI bridge and loads the SensitiveX native library. It is not yet the completed model viewer or texture editor.

## Native build

The Android Gradle Plugin invokes the root `CMakeLists.txt` with the NDK toolchain. The initial CI target is `arm64-v8a` with minimum API level 24. The `sensitivex_native` shared library links the current document and texture core libraries.

## CI

The `SensitiveX Android APK` workflow builds the debug APK on pushes to `main` and `feature/android-app-bootstrap`, and on pull requests targeting `main`. The generated APK is uploaded as the `sensitivex-android-debug` artifact.
