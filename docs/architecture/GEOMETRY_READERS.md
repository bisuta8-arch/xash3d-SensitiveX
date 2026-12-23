# SensitiveX Geometry Readers

**Status:** Initial implementation  
**Format:** GoldSrc Studio Model v10 (IDST)

## Purpose

VertexReader and NormalReader decode the per-SubModel vertex and normal arrays. They are CPU-side format readers and do not depend on rendering.

## Source layout

Each vertex or normal has two parallel arrays:

- one unsigned byte bone index;
- one 12-byte vector of three little-endian float32 coordinates.

The SubModel provides independent count and file-relative offsets for vertex bone-info, vertex coordinates, normal bone-info, and normal coordinates.

## Decoded data

- Vertex: bone index plus position (x, y, z).
- Normal: bone index plus direction (x, y, z).

## Validation

- Validates declared file length and the complete parallel array ranges.
- Checks bone indices against the supplied model bone count.
- Rejects non-finite coordinate components.
- Uses ByteReader for explicit little-endian decoding.
- Returns structured errors and clears partial results on a decoding failure.
- Does not modify source bytes.

## APIs

- read_studio_vertices_v10(file_data, declared_file_length, num_bones, sub_model)
- read_studio_normals_v10(file_data, declared_file_length, num_bones, sub_model)

## Deferred work

- Connect mesh command indices to decoded vertex and normal arrays in a unified geometry object.
- Validate coordinate conventions and normal behavior against reference GoldSrc assets.
- Build normalized triangle buffers for the Model Viewer.
