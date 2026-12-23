# SensitiveX Model System Architecture

**Status:** Proposed architecture  
**Scope:** GoldSrc Studio Model loading, inspection, and runtime representation  
**Initial format target:** Half-Life GoldSrc Studio Model (.mdl), version 10 (`IDST`)  
**Implementation status:** ByteReader, HeaderReader, SectionDirectory, bone SectionReader, and BoneHierarchyValidator source/tests added; local build/test execution pending

## 1. Purpose

The Model System loads, validates, represents, and exposes 3D model data to SensitiveX tools. It is a foundational subsystem for Model Viewer, Model Inspector, Animation and Sequence Viewer, Skin Manager, Texture Editor integration, and model rendering.

The first format target is the Half-Life GoldSrc Studio Model format (.mdl), specifically version 10 identified by the `IDST` signature. Additional versions or variants may be added only after their structures are verified and compatibility tests exist.

This document describes intended architecture. It does not claim that a complete loader, renderer, or editor is already implemented.

## 2. Initial Format Scope

The first implementation target is GoldSrc Studio Model version 10:
- File extension: `.mdl`
- Format identifier: `IDST`
- Version: `10`

The loader must validate the identifier and version before interpreting version-specific structures. This is not the Quake `.mdl` format (`IDPO`) or the Source Engine model format.

The staged data scope includes header metadata, bones and hierarchy, body parts, submodels, meshes, vertices, normals, embedded textures, skin families, sequences, attachments, and hitboxes. Each structure must be verified against the format definition and tested before support is claimed.

Related external texture and sequence-group files are planned compatibility work, not current support.

## 3. Design Goals

- Correct parsing according to verified GoldSrc structures.
- Defensive validation of every file-derived count, offset, range, and cross-reference.
- Separation of parsing from rendering, editing, and UI.
- Preservation of source-format values for inspection and safe editing.
- Stable internal data for higher-level tools.
- Testability without a window or graphics context.
- Incremental format compatibility with regression tests.

## 4. Architectural Position

The Model System depends on Foundation and approved file/resource access. It must not depend on UI or a concrete graphics API.

Model Viewer, Inspector, and Editor consume validated model data. The MDL Loader parses input and invokes validation. Graphics consumes validated geometry through a separate interface; Texture System consumes validated texture references.

## 5. Main Components

### 5.1 Model API

Provides operations to load a model, query metadata and supported features, access validated geometry/textures/skins/sequences, and release resources deterministically. It must not expose pointers into unchecked file offsets.

### 5.2 MDL Loader

The loader uses explicit stages:
1. Read through a bounded input abstraction.
2. Validate the header and supported format/version.
3. Validate top-level counts, offsets, sizes, and ranges.
4. Decode top-level records.
5. Decode nested geometry and mesh references.
6. Decode texture and skin-family data.
7. Decode supported sequence and animation data.
8. Produce validated internal model data.
9. Return structured errors for unsupported or malformed input.

The loader must not create GPU objects, open windows, or modify source files.

### 5.3 Validation

- Check file size before reading.
- Check every offset and byte range against available data.
- Check multiplication and addition for overflow.
- Reject invalid counts and indices.
- Apply documented limits to resource-intensive structures.
- Validate cross-references before exposing data.
- Avoid unbounded allocations from file-provided values.
- Return deterministic structured errors.

Validation must not rely on assertions for malformed external input.

### 5.4 Internal Model Representation

Conceptual data groups include header metadata; bones and hierarchy; body parts and submodels; vertices and normals; meshes and triangle commands; texture descriptors; skin mappings; sequences and animation; attachments and hitboxes.

The representation should distinguish original source values, normalized values, and derived rendering data. Derived data must not overwrite decoded source data.

### 5.5 Texture References

The Model System provides validated texture names, dimensions, format metadata, pixel/palette references, and skin-family mappings where supported. The Texture System owns decoding, display, replacement, and export.

### 5.6 Animation and Sequence Data

Sequence descriptors and animation channels are decoded separately from UI playback. Animation sampling consumes validated sequence and bone data.

### 5.7 Model Inspector

The Inspector exposes validated metadata, counts, warnings, and unsupported features. It must not display unchecked offsets as trusted model data.

## 6. Current Parsing Pipeline

The current implementation is an incremental foundation, not yet a complete MDL loader:

1. **ByteReader** — bounded little-endian primitive reads.
2. **HeaderReader** — decodes the GoldSrc v10 header field-by-field.
3. **SectionDirectory** — validates top-level count/offset ranges.
4. **SectionReader** — decodes the fixed-size bone records.
5. **BoneHierarchyValidator** — validates parent references, detects cycles, identifies roots, and prepares a parent-before-child order.

Body parts, submodels, meshes, vertices, normals, textures, skins, and animation records remain future work.

## 7. Data Ownership and Lifetime

The resource layer owns the input buffer. The loader owns temporary parsing state. A loaded model owns decoded data or a documented immutable backing store. Consumers receive read-only views unless using an explicit editing API. Texture working images and GPU resources are owned by their respective systems.

The initial implementation favors predictable ownership over premature zero-copy optimization.

## 8. Editing and Export Boundary

The Model System is initially a loader and validated data provider, not a general-purpose binary editor. Editing/export must preserve source data, track changes explicitly, validate replacements, avoid overwriting originals by default, and reload exported files through the validator. Round-trip preservation must not be promised until tested.

## 9. Error Handling

Errors should distinguish resource access failure, unsupported format/version, truncation, invalid header, out-of-range offsets, invalid counts or overflow, invalid references, unsupported features, and allocation failure. Diagnostics may include section names and byte offsets without exposing unsafe pointers.

## 10. Testing Strategy

Use generated fixtures and legally obtained or user-provided model samples. Tests should cover valid minimal files, representative nested structures, textures and skins, sequences, truncated boundaries, invalid offsets/counts, arithmetic overflow, and invalid cross-references.

Parser tests must run without a graphics context. Malformed input must fail safely. Do not redistribute copyrighted game assets unless permission allows it.

## 11. Dependencies and Boundaries

1. Model System may depend on Foundation and resource/file abstractions.
2. It must not depend on Model Viewer UI.
3. It must not depend on OpenGL, OpenGL ES, or another concrete graphics API.
4. Texture System and Graphics consume validated data through defined interfaces.
5. Circular dependencies among Model System, Texture System, and Graphics are not allowed.

## 12. Implementation Milestones

1. Verify the upstream Xash3D FWGS baseline and GoldSrc MDL structures.
2. [x] Implement bounded Foundation ByteReader.
3. [x] Decode and validate the GoldSrc v10 header.
4. [x] Validate top-level sections in SectionDirectory.
5. [x] Decode GoldSrc v10 bone records in SectionReader.
6. [x] Validate bone parent relationships and hierarchy cycles.
7. Decode body parts, submodels, and geometry references.
8. Validate nested offsets and cross-references.
9. Add texture, skin-family, and sequence metadata.
10. Connect validated model data to a basic Model Viewer.

**Completion criterion:** SensitiveX safely loads its documented GoldSrc MDL scope, exposes stable model data to tools, and rejects malformed input without depending on a graphics context.

---

**SensitiveX — Explore Models. Understand Textures. Build Your Workflow.**
