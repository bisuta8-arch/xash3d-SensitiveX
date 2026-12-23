# Xash3D Studio Model Analysis

## 1. Purpose

This document records how SensitiveX can learn from the Xash3D FWGS Studio Model implementation while preserving an independent architecture.

SensitiveX is planned as a cross-platform GoldSrc Model Viewer and Texture Editing Toolkit. It is not intended to require the complete Xash3D game engine in order to inspect a model.

This document is an architectural analysis, not a claim that the described SensitiveX components have already been implemented.

## 2. Reference Sources

The following Xash3D FWGS files were reviewed as implementation references:

- `engine/studio.h` — Studio Model format structures and related definitions.
- `engine/common/mod_studio.c` — runtime Studio Model loading and processing.
- `ref/gl/gl_studio.c` — OpenGL Studio Model rendering.
- `utils/mdldec/mdldec.c` — MDL decoding utility.
- `utils/mdldec/texture.c` — texture and palette handling in the decoding utility.

Upstream reference links:

- https://github.com/FWGS/xash3d-fwgs/blob/master/engine/studio.h
- https://github.com/FWGS/xash3d-fwgs/blob/master/engine/common/mod_studio.c
- https://github.com/FWGS/xash3d-fwgs/blob/master/ref/gl/gl_studio.c
- https://github.com/FWGS/xash3d-fwgs/blob/master/utils/mdldec/mdldec.c
- https://github.com/FWGS/xash3d-fwgs/blob/master/utils/mdldec/texture.c

The upstream branch may change. Before implementation, SensitiveX must record the exact upstream commit and re-check relevant definitions against that revision.

## 3. Main Findings

### 3.1 Format definitions

`engine/studio.h` is a useful reference for the binary structures used by GoldSrc Studio Models, including model headers, bones, body parts, submodels, meshes, textures, skin references, and animation/sequence-related data.

SensitiveX should document the exact supported MDL versions and validate its own parser against the corresponding format definitions. It should not assume that every version or extension is supported.

### 3.2 Runtime loader

`engine/common/mod_studio.c` provides valuable reference material for how Xash3D loads and processes Studio Models.

However, this loader is part of a game engine. It relies on engine-level facilities and internal types, such as resource/file handling, memory management, caching, and other runtime systems.

**Decision:** do not copy the complete runtime loader into SensitiveX as the Model System. Use it as a technical reference, then implement an independent MDL reader and validator behind SensitiveX-owned interfaces.

### 3.3 Renderer

`ref/gl/gl_studio.c` is a reference for rendering Studio Models in Xash3D's OpenGL renderer.

**Decision:** treat it as a rendering reference only. The SensitiveX Model System must not depend on this renderer. A future SensitiveX Graphics layer should consume validated, renderer-independent model data and provide its own rendering backend.

### 3.4 Texture decoding

The `mdldec` utility and its texture code are useful references for extracting and interpreting model texture data.

GoldSrc model textures may use indexed color and palette data. SensitiveX must not assume that all embedded textures are already ordinary RGB/RGBA images.

**Decision:** texture decoding, palette interpretation, preview, replacement, and export belong to the independent Texture System. Model System should expose validated texture metadata and references without owning editor or display behavior.

## 4. SensitiveX Architecture Boundaries

The planned dependency direction is:

```text
User Interface
    |
Viewer / Inspector / Texture Workspace
    |
Application Services
    |
Model System ----- Texture System
    |                   |
    +------ Foundation-+
              |
       Platform Layer

Graphics is a separate consumer of validated model and texture data.
Xash3D reference code is not a required runtime dependency.
```

The diagram describes intended boundaries, not an existing source tree.

### Foundation

Provides small, platform-independent primitives such as types, logging, assertions, memory utilities, and error handling.

### Model System

Owns:
- MDL file reading and bounds checking;
- format/version validation;
- internal model representation;
- geometry, bone, body-part, mesh, skin, sequence, and animation metadata;
- validated references to texture data.

It does not own:
- UI widgets;
- graphics API calls;
- texture editing operations;
- platform-specific file dialogs.

### Texture System

Owns:
- embedded texture decoding;
- palette and indexed-color handling;
- texture preview data;
- texture replacement/import/export workflows;
- skin-family interpretation and editor-facing texture organization.

### Animation System

Consumes validated model animation data and provides sequence inspection and playback sampling independently of the renderer.

### Graphics

Consumes model, texture, and animation data. It owns camera controls, lighting preview, and rendering backends. It must not be required to parse an MDL file.

### Platform Layer

Provides operating-system and device services for Windows, Linux, and Android. Platform-specific code must stay outside the format parser.

## 5. Reuse Policy

SensitiveX will use a selective-reference approach:

| Xash3D area | SensitiveX policy |
|---|---|
| Studio format structures | Use as a reference; adopt definitions only after version and license review |
| Runtime MDL loader | Study algorithms and edge cases; implement an independent loader |
| OpenGL Studio renderer | Use as a rendering reference; build a separate Graphics layer |
| MDL decoder utility | Study texture extraction and palette handling; implement editor-oriented Texture System APIs |
| Engine resource/cache systems | Do not make them mandatory dependencies |

Any copied or adapted source code must retain applicable copyright and license notices and comply with the upstream project's license. Architectural ideas and independently written implementations must be kept distinct from copied source.

## 6. Validation and Robustness Requirements

The SensitiveX loader must treat MDL files as untrusted binary input.

At minimum, implementation and tests must cover:
- file header and supported version checks;
- offsets and counts before reading referenced data;
- integer overflow and range validation;
- truncated files and invalid offsets;
- invalid bone, body-part, model, mesh, texture, and sequence references;
- malformed animation data and external sequence-group references where supported;
- texture dimensions, palette boundaries, and pixel-data ranges;
- clear errors rather than out-of-bounds reads or silent corruption.

The parser should be testable without creating a graphics context.

## 7. Compatibility Questions to Resolve

Before implementation, the project must explicitly decide:
1. Which GoldSrc Studio Model versions are in the first supported scope?
2. Which external texture and sequence-group arrangements will be supported initially?
3. How will unsupported or unknown fields be preserved, reported, or excluded during export?
4. What level of round-trip fidelity can be demonstrated by tests?

SensitiveX must not promise lossless round-trip export until it has tests proving that behavior for each supported format case.

## 8. Implementation Plan

1. Pin and record the exact Xash3D FWGS reference commit used for the analysis.
2. Confirm the initial MDL version scope from format documentation and source.
3. Define a minimal, renderer-independent Model System API.
4. Implement a bounded binary reader and header validator.
5. Add parser tests using valid, truncated, and malformed sample files.
6. Build the internal model representation.
7. Connect validated texture references to the Texture System.
8. Add sequence and animation inspection.
9. Connect the model data to a separate Graphics layer and Model Viewer.
10. Add editing and export only after data ownership and preservation behavior are tested.

## 9. Current Status

This document records architectural decisions and research findings only.

The independent SensitiveX MDL Loader, Validator, Texture System, Animation System, and Graphics layer remain planned work until their source code and tests are added to the repository.
