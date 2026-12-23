# SensitiveX Model System Architecture

**Status:** Proposed architecture  
**Scope:** GoldSrc Studio Model loading, inspection, and runtime representation  
**Initial format target:** Half-Life GoldSrc Studio Model (.mdl), version 10 (`IDST`)  
**Implementation status:** ByteReader, HeaderReader, SectionDirectory, bone SectionReader, BoneHierarchyValidator, BodyPartReader, SubModelReader, MeshReader, TriangleCommandReader, VertexReader, NormalReader, GeometryAssembler, TextureReader, TextureDecoder, and initial Texture Editor Core source/tests added; full local CMake/CTest execution pending

## 1. Purpose

The Model System loads, validates, represents, and exposes 3D model data to SensitiveX tools. It supports the future Model Viewer, Model Inspector, Animation and Sequence Viewer, Skin Manager, Texture Editor integration, and model rendering.

The first format target is the Half-Life GoldSrc Studio Model format (.mdl), version 10 identified by `IDST`. Other variants require separately verified layouts and tests.

## 2. Initial Format Scope

The staged v10 scope includes header metadata, bones and hierarchy, body parts, submodels, meshes, vertices, normals, embedded textures, skin families, sequences, attachments, and hitboxes.

Related external texture and sequence-group files remain planned compatibility work.

## 3. Design Goals

- Correct parsing according to verified GoldSrc structures.
- Defensive validation of every file-derived count, offset, range, and cross-reference.
- Separation of parsing from rendering, editing, and UI.
- Preservation of source-format values for inspection and safe editing.
- Stable internal data for higher-level tools.
- Testability without a graphics context.
- Incremental format compatibility with regression tests.

## 4. Architectural Position

The Model System depends on Foundation and approved file/resource access. It must not depend on UI or a concrete graphics API. Graphics and Texture System consume validated model data through separate interfaces.

## 5. Main Components

### 5.1 Model API

Provides operations to load a model, query metadata and supported features, access validated geometry/textures/skins/sequences, and release resources. It must not expose pointers into unchecked file offsets.

### 5.2 MDL Loader

The loader stages are bounded input, header validation, top-level range validation, record decoding, nested geometry decoding, texture/skin/animation decoding, internal representation creation, and structured error reporting.

The loader must not create GPU objects, open windows, or modify source files.

### 5.3 Validation

Check file size, offsets, ranges, multiplication overflow, counts, indices, and cross-references before exposing data. Avoid unbounded allocations from file-provided values and return deterministic structured errors.

### 5.4 Internal Model Representation

Conceptual groups include header metadata; bones and hierarchy; body parts and submodels; vertices and normals; meshes and triangle commands; texture descriptors; skin mappings; sequences and animation; attachments and hitboxes.

The representation distinguishes original source values, normalized values, and derived rendering data.

### 5.5 Texture and Animation Boundaries

The Model System provides validated texture references and animation descriptors. Texture decoding/editing and animation playback are owned by their respective subsystems, not the binary reader.

## 6. Current Parsing Pipeline

The current implementation is an incremental parser foundation, not a complete MDL loader:

1. **ByteReader** — bounded little-endian primitive reads.
2. **HeaderReader** — decodes the GoldSrc v10 header field-by-field.
3. **SectionDirectory** — validates top-level count/offset ranges.
4. **SectionReader** — decodes fixed-size bone records.
5. **BoneHierarchyValidator** — validates parent references, detects cycles, identifies roots, and prepares parent-before-child order.
6. **BodyPartReader** — decodes body-part descriptors and validates nested SubModel record ranges.
7. **SubModelReader** — decodes SubModel descriptors and validates mesh, vertex-bone-info, vertex, normal-bone-info, and normal array ranges.
8. **MeshReader** — decodes mesh descriptors and validates skin references, normal counts, and the start of non-empty triangle command streams.
9. **TriangleCommandReader** — decodes signed strip/fan groups, validates vertex/normal indices, requires the zero terminator, and checks the derived triangle count.
10. **VertexReader / NormalReader** — decode per-SubModel bone indices and float32 position/direction vectors with range, bone-index, and finite-value validation.
11. **GeometryAssembler** — joins parsed mesh command streams with decoded arrays and expands strips/fans into consistently wound CPU triangles.
12. **TextureReader** — decodes texture descriptors, indexed pixel data, and 256-entry RGB palettes with bounded range validation.
13. **TextureDecoder** — converts indexed pixels and RGB palettes into RGBA8 CPU buffers, including masked palette-index transparency.

The Texture Editor Core is a separate subsystem under `engine/texture`; it owns editable RGBA documents and working buffers, without coupling binary model parsing to UI.

## 7. Data Ownership and Lifetime

The resource layer owns the input buffer. The loader owns temporary parsing state. A loaded model owns decoded data or a documented immutable backing store. Consumers receive read-only views unless using an explicit editing API. Texture working images and GPU resources belong to their respective systems.

## 8. Editing and Export Boundary

The Model System is initially a loader and validated data provider, not a general-purpose binary editor. Editing/export must preserve source data, track changes explicitly, avoid overwriting originals by default, and reload exported files through validation. Round-trip preservation must not be promised until tested.

## 9. Error Handling

Errors distinguish resource access failure, unsupported format/version, truncation, invalid header, out-of-range offsets, invalid counts or overflow, invalid references, unsupported features, and allocation failure.

## 10. Testing Strategy

Use generated fixtures and legally obtained or user-provided model samples. Tests must run without a graphics context and cover valid structures, truncation, invalid offsets/counts, overflow, and invalid references. Do not redistribute copyrighted game assets unless permission allows it.

## 11. Dependencies and Boundaries

1. Model System may depend on Foundation and resource/file abstractions.
2. It must not depend on Model Viewer UI.
3. It must not depend on a concrete graphics API.
4. Texture System and Graphics consume validated data through defined interfaces.
5. Circular dependencies are not allowed.

## 12. Implementation Milestones

1. [x] Implement bounded Foundation ByteReader.
2. [x] Decode and validate the GoldSrc v10 header.
3. [x] Validate top-level sections in SectionDirectory.
4. [x] Decode GoldSrc v10 bone records in SectionReader.
5. [x] Validate bone parent relationships and hierarchy cycles.
6. [x] Decode body-part descriptors and validate nested SubModel ranges.
7. [x] Decode SubModel descriptors and validate mesh, vertex, and normal array ranges.
8. [x] Decode mesh descriptors and validate basic references.
9. [x] Decode triangle strip/fan command streams and validate their indices/counts.
10. [x] Decode vertex and normal values with bone-index validation.
11. [x] Assemble mesh commands and decoded arrays into CPU triangle geometry.
12. [x] Decode embedded texture descriptors, indexed pixels, and RGB palettes.
13. Add skin-family and sequence metadata.
14. Connect validated model data to a basic Model Viewer.

**Completion criterion:** SensitiveX safely loads its documented GoldSrc MDL scope, exposes stable model data to tools, and rejects malformed input without depending on a graphics context.

---

**SensitiveX — Explore Models. Understand Textures. Build Your Workflow.**
