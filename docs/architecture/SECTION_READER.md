# SensitiveX SectionReader

**Status:** Initial GoldSrc v10 bone record reader added; local CMake/CTest execution pending.

## Scope

The first SectionReader stage decodes the fixed-size `mstudiobone_t` array from a validated SectionDirectory. Body-part descriptors are handled by the separate **BodyPartReader**.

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

## Validation

- Checks the directory and declared file bounds.
- Requires the bone range count and size to match the header.
- Validates parent and bone-controller indices.
- Longer parent cycles are checked by BoneHierarchyValidator.
- Finite transform-value validation remains future work.
- Reads fields explicitly through ByteReader and does not modify input bytes.

## API

`read_studio_bones_v10(file_data, header, directory)` returns decoded StudioBoneV10 records or a structured SectionReadError.

## Tests

Fixture tests cover valid decoding, invalid parent and controller indices, short input, inconsistent directory metadata, and an empty bone list. Separate hierarchy tests cover roots, traversal ordering, and cycles.

## Next work

BodyPartReader now handles top-level body-part records and checks nested SubModel array bounds. The next parser stage is decoding those SubModel records.
