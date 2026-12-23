# SensitiveX

**An independent, evolving, multi-platform game engine.**

SensitiveX is an independent game engine project built on the technical foundation of [Xash3D FWGS](https://github.com/FWGS/xash3d-fwgs).

The long-term goal is to develop an architecture of its own while selectively adopting useful, reviewed improvements from Xash3D FWGS. SensitiveX is planned for desktop platforms and Android.

> **Project status:** Early planning and architectural development. The roadmap below describes intended work; it does not imply that the listed systems or platform support have already been implemented.

## Vision

SensitiveX aims to become a modular, maintainable, and extensible game engine with:

- its own architecture and original engine systems;
- a clear separation between platform-independent code and platform-specific implementations;
- support for Windows, Linux, and Android;
- a graphics architecture that can accommodate desktop OpenGL and mobile graphics requirements;
- a controlled process for reviewing and integrating selected upstream improvements.

SensitiveX will evolve progressively. Existing Xash3D functionality will be retained or adapted where it provides a sound technical basis.

## Architectural Direction

SensitiveX follows an **independent architecture with selective Xash3D FWGS integration**.

- **Independent development:** New SensitiveX systems will be designed as part of the project's own codebase.
- **Modularity:** Engine responsibilities will be separated into well-defined subsystems.
- **Platform abstraction:** Shared engine code will not depend directly on a single operating system.
- **Selective upstream integration:** Upstream changes will be reviewed, tested, and adapted before adoption.
- **Compatibility where appropriate:** Existing content, APIs, and workflows will be preserved when technically practical.
- **Incremental evolution:** Architectural changes will be introduced in small, verifiable stages.

## Planned Architecture

The following is a target structure. Directories and components will be added as implementation progresses.

| Subsystem | Planned responsibility |
|---|---|
| Foundation | Common types, logging, assertions, memory utilities, and error handling |
| Core | Engine startup, shutdown, lifecycle, and coordination of subsystems |
| Platform | Operating-system services and platform-specific backends |
| Graphics | Rendering interfaces, graphics backends, and rendering features |
| Lighting | Lighting models and rendering enhancements |
| Models | Model loading, rendering, and animation |
| Audio | Audio playback and device integration |
| Input | Keyboard, mouse, touch, and game controller input |
| Resources | Asset loading, caching, and resource lifecycle |
| Tools | Development, inspection, and debugging utilities |

### Platform targets

- **Windows** — desktop development and runtime.
- **Linux** — desktop development and runtime.
- **Android** — mobile runtime for phones and tablets, with touch input and mobile lifecycle handling.

Platform-specific code will live behind the Platform subsystem. Android support will be developed as a first-class target rather than treated as an afterthought.

### Graphics direction

The graphics subsystem will be designed to separate rendering logic from platform-specific graphics APIs. Desktop and mobile requirements will be evaluated independently. OpenGL ES is a planned graphics path for Android; the final backend design will be confirmed during the graphics architecture phase.

## Development Roadmap

Work will proceed in phases. Each phase should produce a documented, testable result before the project moves to the next major stage.

### Phase 1 — Project foundation and documentation

- Establish the project's goals, scope, and development principles.
- Maintain this README as the high-level project plan.
- Document the relationship with Xash3D FWGS and the upstream integration policy.
- Define naming, directory, coding, and contribution conventions.

**Milestone:** The project's direction and initial development rules are documented.

### Phase 2 — Foundation architecture

- Define common types and naming conventions.
- Design logging and diagnostic facilities.
- Design assertions and error handling.
- Establish memory utility requirements.
- Separate public interfaces from implementation.
- Add initial tests and build integration.

**Milestone:** A small, documented Foundation layer that can be used by other SensitiveX subsystems.

### Phase 3 — Core and platform abstraction

- Define engine initialization and shutdown.
- Establish subsystem ownership and lifecycle rules.
- Design the platform-independent interfaces.
- Plan and implement Windows and Linux backends.
- Define Android application lifecycle integration.

**Milestone:** The engine can initialize and shut down through a consistent architecture on the supported development platforms.

### Phase 4 — Graphics architecture

- Define renderer-facing interfaces.
- Separate rendering features from graphics API details.
- Evaluate desktop rendering requirements.
- Design the Android graphics path, including OpenGL ES.
- Establish basic rendering tests.

**Milestone:** A documented graphics architecture with an initial working rendering path.

### Phase 5 — Models and lighting

- Establish model-system boundaries.
- Review existing model rendering behavior.
- Develop and test lighting improvements.
- Keep changes isolated from unrelated rendering paths.

**Milestone:** Model and lighting work is integrated through documented interfaces and regression tests.

### Phase 6 — Audio and input

- Establish audio interfaces and device handling.
- Support keyboard, mouse, and game controllers.
- Add touch input and mobile control considerations for Android.
- Test input and audio behavior across platforms.

**Milestone:** Common audio and input interfaces with platform-specific implementations.

### Phase 7 — Resources and tools

- Design resource loading and lifetime management.
- Establish asset validation and diagnostic tools.
- Add development and debugging utilities.

**Milestone:** A consistent resource workflow and a basic developer toolset.

### Phase 8 — Android integration and multi-platform validation

- Integrate the Android platform backend with Core.
- Handle Android application lifecycle, app suspension, and resume.
- Validate touch input, audio, graphics, and resource loading on devices.
- Establish repeatable Android build and packaging steps.
- Run regression tests across Windows, Linux, and Android.

**Milestone:** A reproducible Android build and a tested runtime on supported devices.

### Phase 9 — Stabilization and evolution

- Improve performance and reliability.
- Expand automated tests.
- Review architecture boundaries and remove unnecessary coupling.
- Evaluate selected upstream Xash3D FWGS updates.
- Update documentation as the implementation changes.

**Milestone:** A more stable multi-platform engine with a sustainable development process.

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
│   ├── graphics/
│   ├── lighting/
│   ├── models/
│   ├── audio/
│   ├── input/
│   └── resources/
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

This is a planned layout, not a description of the repository's current contents. The structure may be adjusted as implementation decisions are validated.

## Xash3D FWGS Integration Policy

Xash3D FWGS is the technical starting point and an upstream reference for SensitiveX.

Every upstream change considered for adoption should be:

1. reviewed for relevance to SensitiveX;
2. checked for compatibility with the project's architecture and target platforms;
3. tested where practical;
4. documented with its origin and any SensitiveX-specific modifications.

Upstream changes will not be merged automatically. SensitiveX-specific architecture and original work will remain distinguishable from imported improvements.

## Current Priorities

1. Finalize this project plan.
2. Define the Foundation architecture in `docs/architecture/FOUNDATION.md`.
3. Establish initial coding and build conventions.
4. Implement and test the first Foundation components.
5. Plan the Core and Platform interfaces, including Android.

## License

See [LICENSE](LICENSE) for licensing information.

---

**SensitiveX — Independent Architecture. Multi-Platform Evolution.**
