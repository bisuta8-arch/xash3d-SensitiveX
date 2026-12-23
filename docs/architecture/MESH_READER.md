# SensitiveX MeshReader

**Status:** Initial implementation  
**Format:** GoldSrc Studio Model v10 (IDST)

## Purpose

MeshReader decodes fixed-size mstudiomesh_t descriptors referenced by each decoded SubModel. It does not interpret the variable-length triangle command stream.

## Record layout

The v10 mesh descriptor is 20 bytes:

| Field | Type | Meaning |
|---|---:|---|
| numtris | int32 | Triangle count |
| triindex | int32 | File-relative offset to triangle commands |
| skinref | int32 | Index into the model skin reference table |
| numnorms | int32 | Number of normals used by this mesh |
| unused | int32 | Preserved legacy field |

## Validation

- Validates declared file length against the supplied byte span.
- Validates each SubModel mesh descriptor range using checked arithmetic.
- Decodes fields explicitly as little-endian values.
- Rejects negative triangle/normal counts.
- Checks skin reference against the supplied skin-reference count.
- Checks mesh normal count does not exceed the owning SubModel normal count.
- For non-empty meshes, checks that the triangle command stream begins with an in-file 16-bit command word.
- Preserves the unused field and original file-relative triangle offset.

The complete triangle stream is variable-length and terminated by a zero command. Its full bounds and topology are not validated here; that belongs to TriangleCommandReader.

## API

read_studio_meshes_v10(file_data, declared_file_length, num_skin_references, sub_models)

Returns decoded descriptors or a structured MeshReadError. Input bytes are never modified.

## Deferred work

- Decode signed triangle strip/fan command groups.
- Validate every vertex and normal index against the owning SubModel.
- Confirm derived triangle count against numtris.
