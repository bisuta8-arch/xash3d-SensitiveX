# SensitiveX Foundation Architecture

**Status:** Proposed architecture  
**Scope:** Initial design for the Foundation layer  
**Implementation status:** Not yet implemented

## 1. Purpose

Foundation is the lowest shared software layer of SensitiveX. It provides small, stable building blocks used by higher-level engine systems.

Foundation must remain compact, predictable, testable, and independent of graphics, audio, game logic, and operating-system APIs.

The initial design describes responsibilities and boundaries. It does not prescribe implementation details that have not yet been validated against the engine's source language, build system, and existing Xash3D code.

## 2. Design Goals

- **Platform independence:** Common Foundation interfaces must work on Windows, Linux, and Android.
- **Minimal dependencies:** Foundation should depend only on the language runtime and explicitly approved low-level dependencies.
- **Small public API:** Expose only functionality needed by multiple engine subsystems.
- **Clear ownership:** Every allocation, resource, and error path must have documented ownership and lifetime rules.
- **Testability:** Components should be testable without starting the renderer or the full engine.
- **Incremental evolution:** Keep the first implementation small and extend it only when real engine requirements appear.
- **Upstream awareness:** Reuse compatible Xash3D FWGS facilities when appropriate, but keep SensitiveX interfaces and decisions explicit.

## 3. Architectural Position

Foundation sits below Core and all other engine subsystems.

Expected dependency direction:

```text
       Core / Graphics / Audio / Input / Resources
                         |
                      Foundation
                         |
              Language runtime / approved
                 low-level dependencies
```

Foundation must not depend on Core, Graphics, Audio, Input, Resources, or game-specific code.

Platform-specific operations should be supplied through narrow interfaces or adapters. Foundation must not directly include Windows, Linux, or Android platform headers in its public interfaces.

## 4. Initial Components

### 4.1 Types

**Responsibility:** Provide shared, unambiguous primitive and common project types.

Initial scope:
- fixed-width integer types where required;
- project-wide boolean and size conventions, if the language/runtime does not already provide suitable standard types;
- common constants and compile-time checks;
- explicit naming and signedness conventions.

Rules:
- Prefer standard language types when they meet the requirement.
- Avoid redefining standard types without a compatibility reason.
- Do not add large math, container, or string frameworks to the initial Types component.
- Keep ABI-sensitive definitions documented.

Proposed interface area: `sx_types`.

### 4.2 Log

**Responsibility:** Provide a consistent diagnostic message interface.

Initial scope:
- severity levels: trace/debug, info, warning, error, fatal;
- formatted messages where supported by the chosen language;
- optional category or subsystem tag;
- a replaceable output sink so platform code can route messages to a console, debugger, or Android logging facility.

Rules:
- Logging must not require the graphics system or window creation.
- Avoid hidden allocation in low-level logging paths where practical.
- Define behavior for messages emitted before full engine initialization.
- Logging must not silently become a general event or telemetry system.

Proposed interface area: `sx_log`.

### 4.3 Assert

**Responsibility:** Detect programmer errors and violated internal invariants during development.

Initial scope:
- debug assertions;
- expression, file, and line information;
- optional diagnostic callback integrated with Log.

Rules:
- Assertions are for programming errors, not normal runtime input validation.
- Release-build behavior must be explicitly defined.
- A failed assertion must not continue execution when doing so could corrupt state or memory.
- Platform-specific break or trap behavior belongs behind an implementation boundary.

Proposed interface area: `sx_assert`.

### 4.4 Memory

**Responsibility:** Establish safe, explicit conventions for memory operations and ownership.

Initial scope:
- wrappers for basic allocation, reallocation, and deallocation only if they provide a real portability, diagnostics, or integration benefit;
- documented ownership and lifetime conventions;
- overflow-safe size calculations where needed;
- optional allocation diagnostics in development builds.

Rules:
- Do not introduce a custom general-purpose allocator in the first implementation.
- Do not hide ownership transfers.
- Every allocation must have a clear matching release path.
- Allocator replacement or custom pools may be considered later, after profiling demonstrates a need.

Proposed interface area: `sx_memory`.

### 4.5 Error

**Responsibility:** Represent and propagate failures consistently across Foundation and higher-level systems.

Initial scope:
- a documented error-code convention;
- readable diagnostic messages;
- clear distinction between recoverable errors and fatal initialization failures;
- deterministic behavior when an error is reported.

Rules:
- Do not use a global mutable “last error” as the only error-reporting mechanism.
- Prefer explicit return values or result structures compatible with the project's chosen language and existing codebase.
- Error reporting must not depend on UI, audio, or graphics.
- Avoid duplicating information already provided by Log.

Proposed interface area: `sx_error`.

## 5. Public API and Internal Implementation

Foundation should separate public declarations from private implementation where the build and source language make that separation practical.

Proposed conceptual layout:

```text
engine/
  foundation/
    include/
      sx/
        sx_types.h
        sx_log.h
        sx_assert.h
        sx_memory.h
        sx_error.h
    src/
      sx_log.c
      sx_assert.c
      sx_memory.c
      sx_error.c
    tests/
```

This is a target layout, not a statement that these files or directories already exist. File extensions and exact directory placement must be aligned with the verified project language and build conventions before implementation.

## 6. Dependency Rules

1. Types must not depend on other Foundation components.
2. Log may use Types, but must not depend on Core or platform-specific APIs.
3. Assert may report through Log, while remaining safe during early startup.
4. Memory may use Types and Log for optional diagnostics; it must not require a custom allocator.
5. Error may use Types and optionally Log, but must not create circular dependencies.
6. Higher-level systems may depend on Foundation; Foundation must never depend on them.

Circular dependencies are not allowed.

## 7. Platform Integration

Foundation is platform-neutral by default.

Platform-specific output or low-level behavior must be connected through explicit adapters owned by the appropriate platform layer. Examples include:
- Windows debugger or console output;
- Linux terminal or debugger output;
- Android log output.

These are integration targets, not requirements to include platform SDK headers in Foundation's public API.

## 8. Testing Strategy

Each component should have focused tests that can run without launching the full engine.

Initial test coverage:
- Types: compile-time size and signedness checks.
- Log: severity filtering, formatting, and output-sink behavior.
- Assert: debug/release configuration behavior.
- Memory: allocation failure handling, size overflow checks, and ownership conventions.
- Error: code validity, message availability, and propagation behavior.

Tests must be adapted to the build and test infrastructure selected for the repository.

## 9. Explicitly Out of Scope for the First Version

The initial Foundation layer will not implement:
- a custom memory allocator or memory pool framework;
- a job system or thread pool;
- a profiler;
- a configuration system;
- a general-purpose container library;
- a reflection or serialization framework;
- platform windowing, graphics, audio, filesystem, or input backends.

These may be designed as separate systems when justified by concrete requirements.

## 10. Confirmed Project Decisions

The project has selected the following implementation baseline:

- **Primary language:** C++20 for new SensitiveX modules.
- **Build system:** Waf.
- **Initial target platforms:** Windows, Linux, and Android.
- **Initial format consumer:** GoldSrc Studio Model v10 (`IDST`).

These decisions establish the direction, but do not imply that the compiler configuration, Waf scripts, platform toolchains, or source modules have already been added. The first build-system milestone must verify C++20 support on each selected compiler and target.

Existing Xash3D FWGS C and C++ code must retain its own verified language requirements. Selecting C++20 for new SensitiveX modules does not mean forcing the entire upstream engine to C++20.

No existing upstream facility should be replaced merely for naming consistency. Compatibility and a small migration surface take priority.

## 11. Implementation Milestones

1. Record the C++20 and Waf decisions in the project implementation plan.
2. Establish a minimal Waf configuration for a standalone SensitiveX library and tests, without importing the full engine.
3. Verify C++20 compiler support and warning configurations on the first desktop toolchain.
4. Finalize public naming and component boundaries.
5. Implement Types and the smallest useful Log interface.
6. Add Assert and Error with tests.
7. Add only the Memory utilities required by real call sites.
8. Integrate Foundation into the Binary Reader and validate on desktop.
9. Validate platform adapters and Android compatibility as the Platform layer is introduced.

**Foundation completion criterion:** Higher-level SensitiveX systems can use a documented, tested set of common interfaces without depending on platform-specific implementation details.

---

**SensitiveX — Independent Architecture. Multi-Platform Evolution.**
