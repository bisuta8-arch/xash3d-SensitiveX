# SensitiveX BodyPartReader

**Status:** Initial GoldSrc v10 body-part descriptor reader and tests added; local full-project CMake/CTest execution pending.

## Scope

BodyPartReader decodes the top-level `mstudiobodyparts_t` records. It also validates the byte ranges occupied by each body's nested `mstudiomodel_t` array. It does not yet decode the submodel records or their geometry.

## Body-part record layout

| Field | Type | Size |
|---|---|---:|
| name | char[64] | 64 bytes |
| num_models | int32 | 4 bytes |
| base | int32 | 4 bytes |
| model_index | int32 | 4 bytes |
| **Total** | | **76 bytes** |

## Nested submodel range

For a body part with one or more models, `model_index` is treated as a file-relative byte offset to its submodel array. The reader checks the full range using the v10 submodel record size of 112 bytes per entry, with overflow-safe multiplication and subtraction-based bounds checks against both the declared MDL length and supplied byte span.

A zero-model body part does not require a submodel offset. The reader preserves `base` without imposing additional semantic assumptions.

## Safety and ownership

- Requires a valid SectionDirectory and a BodyParts section when the header declares body parts.
- Verifies section count, size, and file bounds before decoding.
- Reads every field explicitly with Foundation ByteReader.
- Rejects negative model counts and invalid nested submodel ranges.
- Does not cast file bytes to native structs or modify the input buffer.
- Returns structured errors and clears partial results after a fatal record error.

## API

`read_studio_body_parts_v10(file_data, header, directory)` returns decoded body-part descriptors or a structured BodyPartReadError.

## Tests

Generated fixtures cover a valid descriptor and nested submodel range, negative model count, submodel offset inside the header, truncated nested submodel range, inconsistent directory metadata, empty body-part list, and a short input span.

## Next step

SubModelReader now decodes the 112-byte `mstudiomodel_t` descriptor and validates mesh, vertex-bone-info, vertex, normal-bone-info, and normal array ranges. Mesh records and triangle command streams are the next stage.
