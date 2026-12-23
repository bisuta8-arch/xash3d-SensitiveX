# CMake Build Guide

**Build system:** CMake  
**Minimum CMake version:** 3.25  
**Language standard:** C++20  
**Recommended generator:** Ninja

SensitiveX uses CMake as its sole project build system. Waf is no longer part of the build workflow.

## Requirements

- CMake 3.25 or newer.
- A C++20-compatible compiler:
  - MSVC 2022 or newer;
  - GCC 11 or newer;
  - Clang 14 or newer.
- Ninja (recommended) or a supported native CMake generator.

## Configure and build

From the repository root:

```sh
cmake --preset default
cmake --build --preset default
ctest --preset default
```

The default preset creates a Debug build in `build/` and enables tests.

For a Release build:

```sh
cmake --preset release
cmake --build --preset release
```

## Visual Studio generator

CMake can generate Visual Studio projects without Ninja:

```powershell
cmake -S . -B build-vs -G "Visual Studio 17 2022" -A x64
cmake --build build-vs --config Debug
ctest --test-dir build-vs -C Debug --output-on-failure
```

## Android

Android builds will use the Android NDK CMake toolchain file. The exact application targets, ABI matrix, SDK/NDK versions, and packaging flow will be specified when the Android platform layer is implemented.

A future Android configure command will follow this pattern:

```sh
cmake -S . -B build-android \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-<api-level>
```

The placeholder API level must be replaced with the project's selected minimum Android API level.

## Current targets

- `sx_foundation`: static Foundation library.
- `test_foundation`: initial Foundation test executable.
- `foundation.basic`: CTest test.

Only the currently implemented Foundation source and test are included. Model System and ByteReader targets will be added as their source files are implemented.

## Build-system policy

- CMake is the single source of truth for project builds.
- C++20 is required for new SensitiveX C++ modules.
- Tests are registered through CTest.
- Platform-specific configuration belongs in dedicated CMake modules or target properties as the platform layer grows.
- Do not reintroduce Waf build scripts or parallel build definitions.
