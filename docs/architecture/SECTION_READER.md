# SensitiveX SectionReader

**Status:** Initial GoldSrc v10 bone record reader added; local CMake/CTest execution pending.

## Scope

The first SectionReader stage decodes the fixed-size `mstudiobone_t` array from a validated SectionDirectory. It does not yet decode body parts, submodels, meshes, vertices, normals, or animation records.

## Bone record layout

| Field | Type | Size |
|---|---|---:|
| name | char[32] | 32 bytes |
| parent | int32 | 4 bytes |
| unused | int32 | 4 bytes |
| bone_controller | int32[6] | 24 bytes |
| value | float32[6] | 24 bytes |
| scale | float32[6] | 24 bytes |
| **Total** | | **112 bytes** |

The name width is verified against the upstream FWGS studio format definition (MAXSTUDIONAME = 32). SensitiveX reads each field explicitly through Foundation ByteReader; it does not cast file bytes to a native C++ structure.

## Validation

- Requires a valid directory and a section count within the fixed directory capacity.
- Requires the declared file length to fit the supplied byte span.
- Requires the bone range count to match the header count.
- Rechecks the bone range byte size and actual input-buffer bounds.
- Validates parent indices: -1 means no parent; other values must refer to an existing bone and cannot refer to the same bone.
- Validates controller references: -1 means no controller; other values must refer to an existing controller.
- Longer parent cycles are checked by the separate **BoneHierarchyValidator** after records have been decoded.
- Finite transform-value validation remains future semantic-validation work.
- Does not modify the input buffer.

## API

`read_studio_bones_v10(file_data, header, directory)` returns decoded StudioBoneV10 records or a structured SectionReadError.

## Tests

The initial fixture tests cover one valid root bone and decoded fields, invalid parent index, invalid controller index, a buffer shorter than the declared file length, inconsistent section range metadata, and an empty bone list.

The separate BoneHierarchyValidator tests cover empty and multiple-root hierarchies, parent-before-child ordering, invalid parent references, and short and longer cycles.

## Next work

1. Decode body-part records and their nested submodel arrays.
2. Decode submodel mesh, vertex, and normal metadata.
3. Add generated fixtures for nested offsets and malformed references.
