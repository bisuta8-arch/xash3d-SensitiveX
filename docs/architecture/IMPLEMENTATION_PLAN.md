# SensitiveX Implementation Plan

**Status:** Approved planning baseline  
**Primary language:** C++20  
**Build system:** Waf  
**Initial format target:** GoldSrc Studio Model v10 (`IDST`)  
**Initial platforms:** Windows and Linux for the first development loop; Android is a planned target to validate in a later platform milestone.

> This document describes the agreed implementation sequence. It does not claim that source code, Waf configuration, or build targets already exist.

## 1. Confirmed Technical Decisions

| Area | Decision |
|---|---|
| Language for new SensitiveX modules | C++20 |
| Build system | Waf |
| Initial model format | GoldSrc Studio Model v10 |
| Architecture | Independent SensitiveX modules with selective Xash3D FWGS integration |
| First executable milestone | Headless tests for the Binary Reader |
| First user-facing milestone | Inspect MDL header and metadata before rendering |

C++20 applies to new SensitiveX modules. It does not automatically change the language standard required by existing Xash3D C or C++ source files.

## 2. Verified Repository Baseline

At the time this plan was written, the SensitiveX repository contains project documentation, a license, and a patch directory. The root does not yet contain an integrated Waf build entry point, a Waf launcher, C++ source modules, or a test target.

Consequences:

- The repository is currently a planning/documentation baseline, not a buildable standalone application.
- The proposed source tree is a target layout, not existing code.
- The first implementation task is to establish a minimal, reproducible build skeleton.
- The existing Xash3D FWGS source tree is a reference/upstream codebase; it must not be assumed to exist inside this repository.

## 3. Build-System Strategy

Waf is selected because it is already used by Xash3D FWGS and can coordinate compiler checks, source targets, and platform-specific build configuration.

SensitiveX should begin with a small independent Waf project rather than copying the complete Xash3D `wscript` and its large dependency graph.

### Initial build requirements

1. Provide a Waf entry point and a documented invocation.
2. Detect the C and C++ compilers required by the selected targets.
3. Verify that the C++ compiler accepts the C++20 language mode.
4. Build a small platform-independent SensitiveX library.
5. Build and run standalone unit tests without a renderer or engine startup.
6. Keep optional platform and graphics dependencies out of the first build.
7. Make compiler warnings visible and enable stronger warnings in development builds.
8. Keep generated build output outside tracked source directories.

### Waf distribution and provenance

Before adding a Waf launcher to the repository, inspect the upstream Waf version used by the selected Xash3D FWGS baseline, its license/provenance, and compatibility with the project's supported Python environment. Pin and document the selected version. Do not copy the full upstream Xash3D build script as the SensitiveX build configuration.

### C++20 policy

- Request C++20 explicitly from the compiler through Waf configuration.
- Fail configuration with a clear message if C++20 is unavailable; do not silently fall back to an older standard.
- Do not apply C++20 flags to existing upstream C sources.
- Keep compiler-specific flags behind Waf configuration checks.
- Record the tested compiler and version for each supported build environment.

## 4. Proposed Initial Source Layout

The following is a proposed structure to introduce incrementally:

```text
SensitiveX/
├── wscript
├── waf
├── engine/
│   ├── foundation/
│   │   ├── include/sx/
│   │   └── src/
│   └── models/
├── tests/
│   └── foundation/
├── docs/
│   ├── architecture/
│   └── format/
├── patches/
├── README.md
└── LICENSE
```

The Waf launcher may be committed only after its version and license have been reviewed. Directory names and public API names may be refined as real code is introduced.

## 5. Implementation Phases

### Phase 0 — Baseline and build design

- Confirm the selected Xash3D FWGS reference revision.
- Record the C++20 compiler and Waf version policy.
- Establish repository coding and formatting conventions.
- Define the minimal Waf targets and test workflow.

**Exit criteria:** The build design is documented and the repository's actual contents are distinguished from planned structure.

### Phase 1 — Minimal Waf build skeleton

- Add the minimal Waf entry point and pinned Waf launcher/distribution as appropriate.
- Configure C++ compiler detection and a mandatory C++20 feature check.
- Add an empty or minimal platform-independent library target.
- Add a standalone test executable target.
- Document configure, build, and test commands.
- Verify a clean configure/build/test cycle on one desktop platform.

**Exit criteria:** A fresh checkout can configure, compile, and run a trivial test without graphics libraries or Xash3D engine initialization.

### Phase 2 — Foundation minimum

Implement only the facilities needed by the first consumer:

- fixed-width types and shared conventions;
- a small error/result contract;
- minimal diagnostics/logging if required by tests;
- explicit ownership and lifetime rules.

Do not build a large general-purpose framework or custom allocator before real call sites require it.

**Exit criteria:** Foundation interfaces compile independently and have focused tests.

### Phase 3 — Binary Reader

Implement a bounded reader over immutable byte storage.

Initial C++20 design guidance:

- `std::byte` for raw bytes;
- `std::span<const std::byte>` for a non-owning bounded view;
- fixed-width integer types from `<cstdint>`;
- explicit little-endian decoding;
- `std::bit_cast` for safe binary32 bit conversion after compile-time representation checks;
- no unaligned structure casts;
- no unchecked offset-plus-length arithmetic;
- explicit error results for all failed operations.

Initial supported operations:

- read u8, i16, u16, i32, u32, and f32;
- read bounded byte ranges and fixed-length fields;
- seek and skip with validation;
- inspect size and cursor position;
- read from an explicit offset without changing the sequential cursor, if needed.

**Exit criteria:** Unit tests cover valid reads, truncated buffers, boundary conditions, overflow attempts, unaligned data, and malformed inputs. Tests run without graphics or engine startup.

### Phase 4 — GoldSrc MDL v10 header parser

- Validate the `IDST` identifier and version 10.
- Read the header fields using Binary Reader only.
- Validate declared lengths, counts, offsets, and file bounds.
- Return a structured header representation without loading/rendering the complete model.

**Exit criteria:** Valid and malformed header fixtures produce deterministic success or explicit errors.

### Phase 5 — MDL validator and data model

- Validate referenced MDL sections and relationships.
- Introduce internal model data types independent of UI and graphics.
- Add parsing incrementally for bones, body parts, models, meshes, textures, skin families, and sequences.
- Keep unsupported fields and extensions explicitly reported.
- Add representative test fixtures.

**Exit criteria:** Supported MDL v10 structures can be inspected safely and independently of the renderer.

### Phase 6 — Texture and animation data

- Decode GoldSrc indexed texture and palette data.
- Handle skin families.
- Research and implement external texture and sequence-group relationships.
- Add animation sampling only after the underlying structures are validated.

**Exit criteria:** Texture and animation data can be inspected and tested independently of rendering.

### Phase 7 — Model Viewer and platform layer

- Define renderer-facing model interfaces.
- Implement camera and basic model presentation.
- Add lighting/material preview.
- Validate Windows and Linux desktop behavior.
- Introduce Android platform integration and graphics backend after the core parser and tests are stable.

**Exit criteria:** A working viewer can load supported test models and display them on validated target platforms.

## 6. Dependency Boundaries

- Foundation must not depend on Model, Graphics, UI, or platform SDKs.
- Binary Reader depends only on Foundation-level types and error conventions.
- MDL parsing depends on Binary Reader, not on Graphics or UI.
- Texture parsing remains separable from model geometry parsing.
- Model Viewer consumes validated model data; it does not parse raw MDL offsets itself.
- Xash3D-specific integration remains behind explicit adapters or optional targets.

## 7. Quality and Safety Requirements

- Treat every model file as untrusted input.
- Validate every offset, count, multiplication, and referenced range before access.
- Avoid implicit structure packing and direct casts from file bytes to C++ structures.
- Keep parser tests independent of graphics and operating-system UI.
- Use sanitizers and fuzzing where supported.
- Preserve original model assets; editing and export must be explicit and non-destructive by default.
- Do not claim compatibility beyond the formats and structures covered by tests.

## 8. First Concrete Coding Milestone

The first code change should not be a complete MDL loader.

It should establish the minimal Waf build skeleton and a test target. Once that builds cleanly, implement the smallest Binary Reader slice and its tests.

Recommended order:

1. Waf configuration and C++20 compiler check.
2. Minimal test executable.
3. Foundation error/result type.
4. Binary Reader bounded byte access.
5. Integer decoding.
6. Floating-point decoding.
7. MDL header parser.

This sequence ensures that every later parser feature is built on a tested foundation.

## 9. Status Tracking

Keep the distinction between planned and implemented work explicit. Update this document when a phase passes its exit criteria; do not mark a phase complete merely because its design has been documented.

---

**SensitiveX — Independent Architecture. C++20. Waf. GoldSrc Model Tools.**
