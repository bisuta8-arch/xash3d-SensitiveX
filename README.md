# SensitiveX

**A multi-platform GoldSrc model viewer and texture editing toolkit.**

SensitiveX is an independent project built on the technical foundation of [Xash3D FWGS](https://github.com/FWGS/xash3d-fwgs). Its primary goal is to provide a modern workspace for viewing, inspecting, and working with Half-Life (GoldSrc) models and their textures.

The project will develop its own architecture while selectively adopting useful, reviewed improvements from Xash3D FWGS. Planned platforms are Windows, Linux, and Android.

> **Project status:** Early planning and architectural development. The roadmap describes intended functionality; it does not imply that the listed systems or platform support have already been implemented.

## Vision

SensitiveX aims to become a modular, maintainable toolkit for GoldSrc model workflows, with:

- a 3D Model Viewer for inspecting models;
- a Texture Editor for viewing, replacing, and preparing model textures;
- model inspection tools for examining model structure and properties;
- animation and sequence preview;
- skin selection and comparison;
- lighting and rendering previews;
- export workflows for supported model and texture data;
- Windows, Linux, and Android support.

The initial focus is Half-Life GoldSrc studio models, especially the MDL format. Support for additional formats may be considered later and will be documented separately.

## Core Applications and Features

| Module | Planned responsibility |
|---|---|
| Model Viewer | Load and display 3D models; camera controls and visual inspection |
| Texture Editor | View, import, replace, and export model textures |
| Model Inspector | Display model metadata and inspect supported model structures |
| Animation Viewer | Preview model animations and movement |
| Sequence Viewer | Browse and preview model sequences |
| Skin Manager | Select, compare, and manage available skin families |
| Material and Lighting Preview | Preview texture appearance and model lighting |
| Export System | Save supported texture data and modified model assets |
| Project Workspace | Organize opened models, textures, and related assets |

These are planned capabilities. Exact format support, editing limits, and export behavior will be defined during implementation and testing.

## Architectural Direction

SensitiveX follows an **independent architecture with selective Xash3D FWGS integration**.

- **Independent development:** SensitiveX-specific tools and systems will be designed as part of this project's own codebase.
- **Modularity:** Model loading, texture handling, rendering, editing, and user interface responsibilities will be separated.
- **Platform abstraction:** Shared code will not depend directly on a single operating system.
- **Selective upstream integration:** Xash3D FWGS changes will be reviewed, tested, and adapted before adoption.
- **Format correctness:** Model and texture data must be parsed and written according to verified format specifications and compatibility tests.
- **Non-destructive workflow:** Original assets should be preserved; editing and export workflows should make it clear when source files are changed or new files are created.
- **Incremental evolution:** Architecture and features will be introduced in small, verifiable stages.

## Technology Baseline

The approved implementation baseline for new SensitiveX modules is **C++20 with CMake**. CMake is the single build system for Windows, Linux, and the planned Android toolchain integration. This does not automatically change the language requirements of existing Xash3D FWGS source files.

## Planned Architecture

The following is a target structure. Directories and components will be added as implementation progresses.

| Subsystem | Planned responsibility |
|---|---|
| Foundation | Common types, logging, assertions, memory utilities, and error handling |
| Core | Application startup, shutdown, lifecycle, and subsystem coordination |
| Platform | Windows, Linux, and Android services |
| Model System | GoldSrc MDL loading, model data, inspection, and animation data |
| Texture System | Texture decoding, import, replacement, skin handling, and export |
| Graphics | 3D rendering, camera, lighting, and preview interfaces |
| Editor | Texture editing workflows and asset operations |
| UI | Model viewer, texture workspace, inspectors, and project interface |
| Resources | Asset loading, caching, and resource lifecycle |
| Tools and Tests | Validation, diagnostics, format tests, and developer utilities |

### Platform targets

- **Windows** — desktop development and primary desktop workflow.
- **Linux** — desktop development and runtime.
- **Android** — mobile model viewing and, where practical, texture editing workflows with touch input and mobile lifecycle handling.

Platform-specific code will live behind the Platform subsystem. Android will be treated as a planned first-class target, with feature availability validated on actual devices.

### Graphics direction

The graphics subsystem will separate model and material presentation from platform-specific graphics API details. Desktop and mobile requirements will be evaluated independently. OpenGL ES is a planned graphics path for Android; the final backend design will be confirmed during the graphics architecture phase.

## Development Roadmap

Work will proceed in phases. Each phase should produce a documented, testable result before the project moves to the next major stage.

### Phase 1 — Project plan and documentation

- Establish project goals and scope around GoldSrc model viewing and texture workflows.
- Maintain this README as the high-level plan.
- Document the relationship with Xash3D FWGS and the upstream integration policy.
- Define naming, directory, coding, and contribution conventions.

**Milestone:** The project's purpose, scope, and initial development rules are documented.

### Phase 2 — Foundation architecture

- Define common types and naming conventions.
- Design logging, assertions, and error handling.
- Establish memory utility requirements.
- Separate public interfaces from implementation.
- Add initial tests and build integration.

**Milestone:** A small, documented Foundation layer for all other SensitiveX subsystems.

### Phase 3 — Core and platform abstraction

- Define application initialization and shutdown.
- Establish subsystem ownership and lifecycle rules.
- Design platform-independent interfaces.
- Plan Windows, Linux, and Android platform backends.

**Milestone:** A minimal application shell with a consistent lifecycle.

### Phase 4 — Model format research and Model System

- Document the supported GoldSrc MDL version and structures.
- Identify and test model header, body part, submodel, mesh, texture, skin, and sequence data handling as applicable.
- Design a robust MDL loading and validation interface.
- Build test fixtures from legally obtained or user-provided assets.

**Milestone:** SensitiveX can safely load and inspect the initially supported MDL data.

### Phase 5 — Graphics and Model Viewer

- Define renderer-facing interfaces.
- Implement model rendering and camera controls.
- Add basic material and lighting preview.
- Validate model geometry, texture mapping, and visual output.

**Milestone:** A working 3D Model Viewer for the supported GoldSrc model scope.

### Phase 6 — Texture System and Texture Editor

- Decode and display model textures.
- Design texture import and replacement workflows.
- Add skin-family selection and preview.
- Define safe export behavior and preserve original assets by default.
- Test palette, indexed texture, and other format-specific behavior where applicable.

**Milestone:** Users can inspect and replace supported model textures and verify the result in the Model Viewer.

### Phase 7 — Inspection and animation tools

- Add model metadata and structure inspection.
- Browse and preview supported sequences and animations.
- Add skin comparison and useful model diagnostics.

**Milestone:** A practical model inspection and animation preview workflow.

### Phase 8 — User interface and Android integration

- Build the Model Viewer and Texture Editor workspaces.
- Add desktop input and touch-friendly controls.
- Integrate Android application lifecycle and graphics path.
- Validate performance and usability on target devices.

**Milestone:** A usable multi-platform application, with platform-specific limitations documented.

### Phase 9 — Export, testing, and stabilization

- Complete supported texture and model export workflows.
- Add regression tests using representative model assets.
- Improve performance, reliability, and error reporting.
- Review architecture boundaries and selected upstream Xash3D FWGS updates.
- Update documentation to match implemented behavior.

**Milestone:** A stable, documented model viewing and texture workflow for supported platforms and formats.

## Repository Structure

The repository will gradually move toward a structure similar to:

```text
SensitiveX/
├── engine/
│   ├── foundation/
│   ├── core/
│   ├── platform/
│   │   ├── windows/
│   │   ├── linux/
│   │   └── android/
│   ├── models/
│   ├── textures/
│   ├── graphics/
│   └── resources/
├── applications/
│   ├── model_viewer/
│   └── texture_editor/
├── integration/
│   └── xash3d/
├── tools/
├── docs/
│   └── architecture/
├── tests/
├── patches/
├── README.md
└── LICENSE
```

This is a planned layout, not a description of the repository's current contents. The structure may change as implementation decisions are validated.

## Xash3D FWGS Integration Policy

Xash3D FWGS is the technical starting point and an upstream reference for SensitiveX.

Every upstream change considered for adoption should be:

1. reviewed for relevance to SensitiveX's model and texture goals;
2. checked for compatibility with the project's architecture and target platforms;
3. tested where practical;
4. documented with its origin and any SensitiveX-specific modifications.

Upstream changes will not be merged automatically. SensitiveX-specific architecture and original work will remain distinguishable from imported improvements.

## Current Priorities

1. Build the CMake project and run the Foundation, ByteReader, and HeaderReader tests on supported desktop toolchains.
2. Add checked count × record-size range validation and explicit format limits for top-level model sections.
3. Build the validated section directory.
4. Decode the first static model records (bones, body parts, and submodels) with fixture-based tests.
5. Expand geometry, texture, skin, and animation parsing before starting the Model Viewer.

## License

See [LICENSE](LICENSE) for licensing information.

---

**SensitiveX — Explore Models. Understand Textures. Build Your Workflow.**
