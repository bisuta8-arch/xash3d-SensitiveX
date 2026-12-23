# SensitiveX Model System Architecture

**Status:** Proposed architecture  
**Scope:** GoldSrc Studio Model loading, inspection, and runtime representation  
**Initial format target:** Half-Life GoldSrc Studio Model (.mdl), version 10 (`IDST`)  
**Implementation status:** Initial ByteReader, GoldSrc v10 HeaderReader, SectionDirectory, and first bone SectionReader source/tests added; local build/test execution pending

## 1. Purpose

The Model System loads, validates, represents, and exposes 3D model data to SensitiveX tools. It is a foundational subsystem for Model Viewer, Model Inspector, Animation and Sequence Viewer, Skin Manager, Texture Editor integration, and model rendering.

The first format target is the Half-Life GoldSrc Studio Model format (.mdl), specifically the version 10 Studio Model format identified by the `IDST` signature. The initial loader scope is deliberately limited to this format version. Additional versions or variants may be added only after their structures are verified and compatibility tests exist.

This document describes intended architecture. It does not claim that a loader, renderer, or editor is already implemented.

## 2. Initial Format Scope

### 2.1 Supported target

The first implementation target is the **GoldSrc Studio Model version 10** format:

- File extension: `.mdl`
- Expected format identifier: `IDST`
- Expected version: `10`

The loader must validate both the identifier and version before interpreting version-specific structures. A file with a different identifier or version must be reported as unsupported; it must not be parsed as version 10.

This scope refers to the GoldSrc Studio Model format, not the Quake `.mdl` format (`IDPO`) and not the Source Engine model format.

### 2.2 Initial data coverage

The version 10 implementation is planned to cover, in staged development:

- header and model metadata;
- bones and bone hierarchy;
- body parts, submodels, meshes, vertices, and normals;
- embedded texture descriptors and texture pixel/palette data;
- skin-family mappings;
- sequence descriptors and animation data;
- supported attachment and hitbox metadata.

Each structure must be implemented only after its layout, offsets, counts, and relationships have been verified against the version 10 format and tested with representative files.

### 2.3 Related external files

The architecture should allow the resource layer to resolve related files when they are required by a model:

- GoldSrc external texture companion files, commonly named with a `T` suffix (for example, `modelT.mdl`);
- external sequence-group files, commonly using numbered companion names (for example, `model01.mdl`).

These companion-file cases are **planned compatibility work**, not a claim of current support. Their naming rules, lookup behavior, validation, and failure handling must be confirmed against the format and test assets before implementation.

### 2.4 Compatibility policy

Version 10 is the first supported target, not a promise that every real-world model variant will work immediately. Unsupported extensions, unusual companion-file arrangements, or malformed structures must produce clear diagnostics. Broader compatibility must be added incrementally with regression tests.

## 4. Design Goals

- **Correct parsing:** Read model data according to verified GoldSrc format definitions.
- **Defensive validation:** Treat every file as untrusted input; validate offsets, counts, sizes, and ranges before accessing data.
- **Separation of concerns:** Keep binary parsing separate from rendering, editing, and UI.
- **Preservation:** Retain enough source information to support inspection and safe editing/export workflows.
- **Stable internal representation:** Expose documented model data to higher-level tools.
- **Texture independence:** Geometry and animation data must not require the Texture Editor or graphics backend.
- **Testability:** Parser and validation logic must run without a window or graphics context.
- **Incremental compatibility:** Add format variants through explicit versioned support, not assumptions.

## 3. Architectural Position

The Model System depends on Foundation and approved low-level resource/file access. It must not depend on the UI or a concrete graphics API.

Logical dependency flow:

- Model Viewer, Inspector, and Editor use the Model System API.
- The API exposes validated model data, texture references, and animation data.
- The MDL Loader parses input and invokes validation.
- File/resource access and Foundation provide lower-level services.
- Graphics consumes model data through a separate rendering interface.
- Texture System consumes validated texture references through a separate interface.

This describes logical responsibilities, not an implemented dependency graph.

## 5. Main Components

### 4.1 Model API

Provides the public interface used by applications and other subsystems.

Expected operations:
- load a model from a resource source;
- query metadata and supported features;
- access validated geometry, meshes, texture references, and skin families;
- access animation sequence and body-part information;
- release model resources deterministically.

The public API must not expose pointers into unvalidated file offsets or require callers to understand the binary MDL layout.

### 4.2 MDL Loader

Decodes the supported GoldSrc Studio Model file structure.

The loader should use explicit stages:

1. Read the file or resource through a bounded input abstraction.
2. Validate the header and supported format identifier/version.
3. Validate declared counts, offsets, and referenced ranges.
4. Decode top-level model structures.
5. Decode geometry and mesh references.
6. Decode embedded texture metadata and skin-family references.
7. Decode supported body-part and animation/sequence metadata.
8. Produce a validated internal model representation.
9. Return structured errors for unsupported, malformed, or truncated input.

The loader must not create GPU objects, open windows, or modify the source file.

### 4.3 Validation

Protects the application from malformed or hostile model files.

Rules:
- Check file size before reading.
- Check every offset and byte range against the available file length.
- Check multiplication and addition for integer overflow before calculating array sizes or ranges.
- Reject negative or unreasonable counts where the format does not permit them.
- Apply documented upper limits to resource-intensive structures.
- Validate indices and cross-references before exposing them to consumers.
- Avoid unbounded allocations based on file-provided values.
- Return useful error codes and diagnostic context when validation fails.

Validation must be deterministic and must not rely on assertions for malformed external input.

### 4.4 Internal Model Representation

Stores decoded data independently of the original binary layout.

Conceptual data groups:
- model header and metadata;
- bones and hierarchy;
- body parts and submodels;
- vertices and normals;
- mesh and triangle-command data;
- texture descriptors and references;
- skin-family mappings;
- sequence and animation descriptors;
- attachment, hitbox, or other supported metadata where required.

Exact structures must be finalized against the verified GoldSrc format definition and actual model samples. Do not assume every field in every MDL version is supported initially.

The internal representation should distinguish:
- source-format values needed for inspection or round-trip preservation;
- normalized values used by viewer and editor tools;
- derived data generated for rendering.

Derived rendering data must not overwrite decoded source data.

### 4.5 Texture References

Expose model texture information without taking ownership of texture editing.

The Model System should provide:
- texture names or identifiers when present;
- dimensions and format metadata supported by the file version;
- validated references to embedded texture pixel and palette data, where applicable;
- skin-family mapping information.

The Texture System owns decoding, display, replacement, and export. The Model System provides validated source data and stable references.

Texture replacement must be represented as an explicit edit or override, not as an unnoticed mutation of the original loaded file data.

### 4.6 Animation and Sequence Data

Make animation structures available to preview tools.

The initial architecture should account for:
- sequence descriptors;
- animation frame and channel data;
- bone hierarchy relationships;
- sequence labels and playback metadata where available.

Animation sampling and playback can be a separate runtime component consuming validated model data. The loader itself should not contain UI playback logic.

### 4.7 Model Inspector Interface

Expose safe metadata for diagnostic and inspection tools.

The inspector may query:
- format identifier and version;
- model name and declared dimensions;
- counts of bones, body parts, submodels, meshes, textures, skins, and sequences;
- validation warnings;
- unsupported features or sections.

Inspector output must be derived from validated model data, not raw unchecked offsets.

## 6. Data Ownership and Lifetime

1. The resource/file layer owns the input stream or source byte buffer.
2. The loader owns temporary parsing state.
3. A successfully loaded model owns its decoded internal data, or references a documented immutable backing store.
4. Consumers receive read-only views unless they use an explicit editing API.
5. The Texture System owns decoded working images and texture-edit state.
6. The renderer owns GPU resources created from model data.
7. Releasing a model must not leave dangling references in the viewer, editor, or renderer.

The first implementation should prefer simple, predictable ownership over premature zero-copy optimization.

## 7. Editing and Export Boundary

The Model System is initially a loader and validated data provider, not a general-purpose binary editor.

Texture replacement and model export require a separate editing/export design:
- preserve original source data;
- track changed assets explicitly;
- validate replacement dimensions and supported texture properties;
- define whether an operation exports a new file or overwrites an existing file;
- never overwrite the user's original model by default;
- re-open and validate exported files with the loader;
- test exported files in compatible GoldSrc tools or runtime environments where practical.

Round-trip preservation of unknown or unsupported data must not be promised until demonstrated by tests.

## 8. Error Handling

The Model System should use Foundation's error conventions.

Errors should distinguish at least:
- file/resource access failure;
- unsupported format identifier or version;
- truncated file;
- invalid header;
- out-of-range offset;
- invalid count or size overflow;
- invalid cross-reference or index;
- unsupported feature;
- allocation failure.

Diagnostics may include the relevant section name and byte offset, but should not expose unsafe pointers or cause the parser to continue after a fatal structural error.

## 9. Testing Strategy

Build a model-format test corpus with legally obtained, user-provided, or project-created test assets.

Initial tests:
- valid minimal model;
- representative model with multiple body parts and submodels;
- model with multiple textures and skin families;
- model with animation sequences;
- truncated file at several structural boundaries;
- invalid header and unsupported version;
- offsets outside the file;
- excessive counts and arithmetic-overflow cases;
- invalid mesh, vertex, bone, or sequence references.

Testing requirements:
- parser tests must run without a graphics context;
- malformed input must fail safely and predictably;
- tests should verify decoded counts and selected known values;
- regression samples should be retained when a parsing bug is fixed;
- exported files should be reloaded and validated.

Do not include copyrighted game assets in the repository unless redistribution is explicitly permitted. Tests can use generated fixtures or locally supplied files.

## 10. Proposed Directory Layout

Conceptual target layout, to be reconciled with the existing repository and build conventions:

    engine/
      models/
        include/
          sx/
            sx_model.h
            sx_model_info.h
            sx_model_error.h
        src/
          sx_model.c
          sx_model_validate.c
          formats/
            goldsrc/
              sx_goldsrc_mdl.h
              sx_goldsrc_mdl_loader.c
        tests/
          model_loader_tests/

Exact language, extensions, and public-header placement must follow the verified Xash3D/SensitiveX source baseline. These paths are not yet implemented.

## 11. Dependencies and Boundaries

1. Model System may depend on Foundation and approved resource/file abstractions.
2. Model System must not depend on Model Viewer UI.
3. Model System must not depend on OpenGL, OpenGL ES, or another concrete graphics API.
4. Texture System may consume validated texture information from Model System.
5. Graphics may consume validated geometry and material references from Model System.
6. Animation preview may consume validated sequence and bone data.
7. Model System must not depend on Texture Editor, renderer, or platform UI.
8. Circular dependencies between Model System, Texture System, and Graphics are not allowed.

## 12. Implementation Milestones

1. Verify the exact Xash3D FWGS baseline and existing GoldSrc MDL loading code.
2. Confirm the supported MDL version and document its structures.
3. Build a small set of safe parser tests and model fixtures.
4. Define the public Model System API and error mapping.
5. [x] Extend the HeaderReader with complete checked top-level section-range validation in SectionDirectory.
6. [x] Decode the first fixed-size model records (GoldSrc bones) through SectionReader.
7. Decode body parts, submodels, and geometry references.
8. Validate nested offsets and cross-references.
7. Add geometry and texture references.
8. Add skin-family and sequence metadata.
9. Connect validated model data to a basic Model Viewer.
10. Expand format coverage only with tests.

**Model System completion criterion:** SensitiveX can load and validate its documented GoldSrc MDL scope, expose stable model data to tools, and reject malformed input safely without depending on a graphics context.

---

**SensitiveX — Explore Models. Understand Textures. Build Your Workflow.**
