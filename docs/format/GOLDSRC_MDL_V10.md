# GoldSrc Studio Model v10 — Binary Format Specification

**Project:** SensitiveX  
**Status:** HeaderReader, top-level SectionDirectory, and initial bone SectionReader added; local build/test execution pending  
**Initial target:** GoldSrc Studio Model, version 10  
**Extension:** `.mdl`  
**Primary identifier:** `IDST`  
**Byte order:** Little-endian for the target format

## 1. Purpose and Scope

This document defines the initial binary-format research scope for SensitiveX's independent GoldSrc Studio Model v10 reader.

It is intended to guide implementation of:
- a bounded binary reader;
- header and directory validation;
- model metadata and structure decoding;
- geometry and mesh decoding;
- texture and skin reference decoding;
- sequence and animation metadata decoding.

This is a format research document. It does not mean that the parser or any of the listed features have already been implemented.

The first implementation target is the classic GoldSrc Studio Model v10 format. Other MDL formats, including Quake `IDPO` and Source Engine model formats, are explicitly outside this scope.

## 2. Reference Material and Provenance

The following upstream file was inspected as a technical reference:

- Xash3D FWGS `engine/studio.h`
  - Reviewed upstream branch: `master`
  - Retrieved blob SHA: `22b903089990b154b2c8cacc483e7c0469df7b94`
  - URL: https://github.com/FWGS/xash3d-fwgs/blob/master/engine/studio.h

Related runtime reference:

- Xash3D FWGS `engine/common/mod_studio.c`
  - Reviewed upstream branch: `master`
  - Retrieved blob SHA: `dbd1d60b0d0fabd582684604a374c50a68a73c85`
  - URL: https://github.com/FWGS/xash3d-fwgs/blob/master/engine/common/mod_studio.c

The branch name `master` is not an immutable reference. These blob SHAs identify the exact retrieved files for this research snapshot. Before implementation, record the corresponding upstream commit and verify the definitions against the intended source revision.

### 2.1 Source and licensing caution

The inspected `studio.h` contains Valve copyright and restrictive source-code terms. SensitiveX must not copy that header or its implementation into the project without a documented legal review confirming that the proposed use is permitted.

This document records format concepts and field-level research. It is not a grant of rights to copy upstream source. Any later use of third-party code or definitions must preserve applicable notices and comply with the relevant license. Prefer an independently written parser based on verified format documentation and legally usable references.

## 3. File Identification

The first eight bytes contain two 32-bit fields:

| Byte offset | Field | Expected value |
|---:|---|---|
| 0 | Identifier | ASCII `IDST` |
| 4 | Version | Integer `10` |

The identifier is a four-byte value. In a little-endian file, the bytes are literally `I D S T`; code should compare bytes or decode the integer consistently rather than rely on host-endian assumptions.

A file must not be treated as a supported v10 model unless both identifier and version match.

The sequence-group companion header uses a different identifier, `IDSQ`, and is not the same as the main `IDST` model header. Companion sequence-group parsing is a separate planned feature.

## 4. Primitive Data Types

The v10 structures researched here use fixed-width values:

| Format type | Width | Interpretation |
|---|---:|---|
| `int32` | 4 bytes | Signed 32-bit integer |
| `uint32` | 4 bytes | Unsigned 32-bit integer / flags |
| `float32` | 4 bytes | IEEE-754 single-precision float |
| `int16` | 2 bytes | Signed 16-bit integer |
| `uint16` | 2 bytes | Unsigned 16-bit integer |
| `uint8` | 1 byte | Unsigned byte |
| `int8` | 1 byte | Signed byte |
| `char[N]` | N bytes | Fixed-size byte array, often a null-terminated name |

Vectors are sequences of three or four float32 values, as specified by the containing structure.

Do not read file data by casting arbitrary byte addresses to native C structures. Read fields explicitly with endian-aware bounded functions. This avoids alignment, padding, strict-aliasing, and host-endian problems.

## 5. Main Header Layout

The researched v10 main header has a 244-byte layout when represented using the fixed-width field widths below. The offsets in this table are byte offsets from the beginning of the main MDL file.

| Offset | Size | Field | Meaning |
|---:|---:|---|---|
| 0 | 4 | ident | File identifier, `IDST` |
| 4 | 4 | version | Format version, expected 10 |
| 8 | 64 | name | Model name |
| 72 | 4 | length | Declared file length |
| 76 | 12 | eyeposition | Ideal eye position |
| 88 | 12 | min | Movement hull minimum |
| 100 | 12 | max | Movement hull maximum |
| 112 | 12 | bbmin | Bounding-box minimum |
| 124 | 12 | bbmax | Bounding-box maximum |
| 136 | 4 | flags | Model flags |
| 140 | 4 | numbones | Bone count |
| 144 | 4 | boneindex | Bone array offset |
| 148 | 4 | numbonecontrollers | Bone-controller count |
| 152 | 4 | bonecontrollerindex | Bone-controller array offset |
| 156 | 4 | numhitboxes | Hitbox count |
| 160 | 4 | hitboxindex | Hitbox array offset |
| 164 | 4 | numseq | Sequence count |
| 168 | 4 | seqindex | Sequence array offset |
| 172 | 4 | numseqgroups | Sequence-group count |
| 176 | 4 | seqgroupindex | Sequence-group array offset |
| 180 | 4 | numtextures | Texture count |
| 184 | 4 | textureindex | Texture descriptor array offset |
| 188 | 4 | texturedataindex | Texture data base offset |
| 192 | 4 | numskinref | Skin reference count |
| 196 | 4 | numskinfamilies | Skin family count |
| 200 | 4 | skinindex | Skin table offset |
| 204 | 4 | numbodyparts | Body-part count |
| 208 | 4 | bodypartindex | Body-part array offset |
| 212 | 4 | numattachments | Attachment count |
| 216 | 4 | attachmentindex | Attachment array offset |
| 220 | 4 | studiohdr2index | Optional/extended header offset |
| 224 | 4 | unused | Reserved/legacy field |
| 228 | 4 | unused2 | Reserved/legacy field |
| 232 | 4 | unused3 | Reserved/legacy field |
| 236 | 4 | numtransitions | Transition-node count |
| 240 | 4 | transitionindex | Transition table offset |

### 5.1 Header validation

The loader must:
1. Ensure the file contains at least the complete header before reading it.
2. Check `ident == IDST`.
3. Check `version == 10`.
4. Read the declared `length` and ensure it is sensible for the supplied file buffer.
5. Validate every count before using it.
6. Validate every non-empty array offset and its complete byte range.
7. Handle zero-count arrays without requiring a meaningful data offset unless the format rules require one.
8. Treat optional or legacy fields according to documented version-10 behavior, not as arbitrary pointers.

The parser must not assume that a declared length larger than the available buffer is safe. A strict initial policy should reject truncated files. Whether trailing bytes beyond the declared length are accepted should be an explicit compatibility decision.

## 6. Offset and Range Rules

Many header fields store offsets to arrays or data blocks. These are file-relative offsets for the main MDL data unless a specific structure documents a different base.

For an array with:
- file-relative offset `offset`;
- element count `count`;
- element size `element_size`;

the parser must validate the multiplication and range without overflow before reading:

```text
count >= 0
element_size > 0
count * element_size does not overflow
offset + count * element_size does not overflow
offset + count * element_size <= available_file_size
```

Implement this with checked arithmetic; do not perform the multiplication first and inspect the result afterward.

Some nested structures contain offsets whose base is not the beginning of the main file. In particular, animation data may be associated with a sequence-group header, and texture image offsets are interpreted relative to the relevant texture file/header context. Each offset field must be documented with its exact base before use.

Never assume every integer field named `index` is an array index; some are byte offsets.

## 7. Main Structure Directory

The main header points to a number of typed arrays and data regions.

| Header fields | Structure family | Purpose |
|---|---|---|
| `numbones / boneindex` | Bone records | Skeleton hierarchy and default transforms |
| `numbonecontrollers / bonecontrollerindex` | Bone-controller records | Controller metadata |
| `numhitboxes / hitboxindex` | Hitbox records | Collision/inspection metadata |
| `numseq / seqindex` | Sequence descriptors | Animation sequence metadata |
| `numseqgroups / seqgroupindex` | Sequence-group records | Animation data grouping |
| `numtextures / textureindex` | Texture descriptors | Names, flags, dimensions, image offsets |
| `numskinref / numskinfamilies / skinindex` | Skin table | Mapping from skin families to texture slots |
| `numbodyparts / bodypartindex` | Body-part records | Body groups and submodel lists |
| `numattachments / attachmentindex` | Attachment records | Attachment points |
| `numtransitions / transitionindex` | Transition table | Sequence transition graph |

This directory is not a guarantee that every section is required for every model. Counts, offsets, and relationships must be validated according to the format.

## 8. Key Record Families

The following descriptions identify the principal records needed by the initial viewer. Exact record sizes and every field offset must be confirmed from the chosen version-10 definition and fixture tests before implementation. The first bone record decoder is now implemented independently using the verified fixed-width layout.

### 8.1 Bones

A bone record contains:
- a fixed-size name;
- parent bone index;
- six controller references;
- six default position/rotation values;
- six compression scale values.

Validation:
- parent must be -1 or a valid bone index;
- reject invalid hierarchy references and detect cycles;
- controller references must be -1 or valid controller indices;
- all floats used by the application must be checked for non-finite values where appropriate.

### 8.2 Bone controllers

A controller record identifies:
- affected bone;
- motion type;
- start and end values;
- controller channel/index.

Validate the bone reference and supported motion types before exposing the record.

### 8.3 Hitboxes

A hitbox record contains:
- bone index;
- hit group;
- minimum and maximum bounds.

Validate the bone index and all bound values. A hitbox is inspection/collision metadata and is not render geometry.

### 8.4 Body parts and submodels

A body-part record contains:
- name;
- number of submodels;
- body selection base;
- offset to its submodel array.

A submodel record contains:
- name;
- mesh count and mesh-array offset;
- vertex count and vertex/bone-reference offsets;
- normal count and normal/bone-reference offsets;
- optional additional weighting-related references in compatible variants.

Validate every nested array relative to the correct file base. Check all mesh vertex/normal references against the owning submodel's counts.

### 8.5 Meshes and triangle commands

A mesh record contains:
- triangle count;
- triangle-command data offset;
- skin reference;
- normal count and legacy/unused field.

The triangle command stream must be decoded according to its own termination and grouping rules; it is not a flat array of ordinary triangle records. The initial parser must document and test the exact command decoding behavior before converting it to an internal triangle list.

Validate every vertex index, normal index, and skin reference. Do not trust the triangle count as a substitute for validating the command stream.

### 8.6 Textures

A texture descriptor contains:
- fixed-size name;
- flags;
- width and height;
- image-data offset.

Texture image data in classic GoldSrc models includes indexed pixel data and a palette. Do not assume the image is stored as pre-expanded RGB/RGBA pixels.

Before decoding:
- validate positive, bounded dimensions;
- validate pixel-count multiplication;
- validate pixel data range;
- validate palette location and size according to the verified v10 texture layout;
- keep palette/indexed source data available for faithful editing workflows.

The exact palette layout and offset base must be verified against format documentation and real test fixtures before coding.

### 8.7 Skin families

The skin table maps skin-family entries to texture slots. The conceptual table dimensions are:

```text
numskinfamilies × numskinref
```

Validate multiplication, table range, and each referenced texture index. The UI should expose skin families as selectable variants without mutating the original source data.

### 8.8 Sequences and animation

Sequence descriptors include sequence names, frame rate, flags, frame count, blend information, bounding information, sequence-group selection, and offsets to related data.

Animation records use compact channel data and must be decoded according to the format's run-length/compressed animation representation. The parser must not treat animation blocks as a simple array of float transforms.

Validate:
- sequence-group references;
- animation offsets relative to the correct sequence-group header;
- frame counts and blend counts;
- all compressed animation run boundaries;
- bone/channel relationships.

Animation playback and sampling should be implemented as a separate component consuming validated records.

## 9. Companion Files

The architecture should support resolving related files, but this is not part of the first minimal single-file parser milestone.

### 9.1 External texture companion

Some GoldSrc model workflows use a companion model file with a `T` suffix, commonly named like `modelT.mdl`, for external textures.

SensitiveX must verify the exact lookup and header/data rules against real fixtures. A missing or invalid companion file must produce a clear diagnostic and must not cause unsafe fallback reads.

### 9.2 External sequence groups

Sequence groups may store animation data outside the main model file. The sequence-group header uses the `IDSQ` identifier and contains a version, name, and declared length.

The sequence descriptor's animation offsets must be interpreted relative to the correct sequence-group data context, not blindly relative to the main MDL file.

Companion sequence-group support should follow the main header, geometry, and texture metadata milestones.

## 10. Parser Architecture

Recommended independent implementation stages:

1. **ByteReader** — bounded little-endian reads for fixed-width integers and floats. Initial C++20 implementation and tests have been added; local build/test execution remains pending.
2. **HeaderReader** — initial field-by-field decoder for the 244-byte v10 main header is implemented in `engine/model/studio_header.cpp`; it checks `IDST`, version 10, declared length, non-negative counts, and basic top-level offsets.
3. **SectionDirectory** — implemented initial top-level fixed-record range validation with checked arithmetic; nested structures and format-specific semantic limits remain future work.
4. **SectionReader** — initial bone record decoding is implemented; decode the remaining validated record families.
5. **CrossReferenceValidator** — validate indices and relationships between sections.
6. **ModelBuilder** — produce SensitiveX-owned internal data.
7. **Diagnostics** — return structured errors and warnings with section and byte-offset context.

The parser must not:
- cast arbitrary file bytes to native structs;
- create graphics resources;
- depend on UI code;
- mutate the input buffer;
- perform unbounded allocations based on file values;
- continue after a fatal structural error.

## 11. Validation and Error Cases

The initial test corpus should include:
- valid minimal v10 model;
- valid model with multiple body parts;
- model with multiple meshes and triangle commands;
- model with multiple embedded textures and skin families;
- model with multiple sequences;
- truncated header;
- wrong identifier;
- unsupported version;
- declared length smaller than required data;
- offsets before the header or beyond the file;
- count/size multiplication overflow;
- invalid parent bone and cyclic hierarchy;
- invalid vertex, normal, mesh, skin, and sequence references;
- malformed triangle command stream;
- malformed compressed animation run;
- invalid texture dimensions or palette range.

Every malformed fixture must fail safely and deterministically.

## 12. Implementation Milestones

### Milestone A — Header reader
- [x] Implement bounded little-endian primitive reads.
- [x] Decode the main header field-by-field.
- [x] Validate identifier, version, declared length, non-negative counts, and basic section offsets.
- [x] Add initial unit tests for valid and malformed headers.
- [ ] Run the CMake build and CTest suite on a local supported toolchain.

### Milestone B — Section directory
- [x] Validate complete top-level fixed-record count/offset ranges.
- [x] Add checked multiplication and subtraction-based range validation.
- [x] Build a fixed-capacity section directory without decoding full model content.
- [ ] Validate nested offsets and cross-section relationships.

### Milestone C — Static geometry
- [x] Decode fixed-size bone records through the bounded ByteReader.
- [x] Validate bone parent and controller indices.
- [ ] Decode body parts, submodels, meshes, vertices, normals, and triangle commands.
- [ ] Add hierarchy-cycle and geometry cross-reference tests.

### Milestone D — Textures and skins
- Decode texture descriptors, indexed pixels, palette data, and skin-family mapping.
- Keep source texture representation separate from editor working images.

### Milestone E — Sequences
- Decode sequence descriptors and sequence-group metadata.
- Implement animation stream decoding only after its exact binary rules are covered by tests.

### Milestone F — Companion resources
- Add external texture and sequence-group resolution with explicit diagnostics and test fixtures.

## 13. Open Verification Items

The following must be verified before the corresponding parser code is written:
- exact v10 record sizes and offsets for every nested structure;
- triangle-command stream termination and strip/fan conversion;
- texture palette byte layout and texture data offset base;
- animation run-length encoding details and offset bases;
- sequence-group file naming and resolution rules;
- behavior of optional/legacy header fields in real-world v10 assets;
- compatibility differences between original GoldSrc assets and engine-specific extensions.

No claim of universal compatibility or lossless round-trip export is made by this specification.

## 14. Completion Criteria

The first v10 loader milestone is complete when SensitiveX can:
- identify and validate a v10 `IDST` header;
- reject unsupported and malformed files safely;
- build a validated section directory;
- expose documented metadata without a graphics context;
- pass automated tests for valid and malformed fixtures.

Geometry, textures, animation, and companion-file support are subsequent milestones and must each have their own tests.

---

**SensitiveX — Explore Models. Understand Textures. Build Your Workflow.**
