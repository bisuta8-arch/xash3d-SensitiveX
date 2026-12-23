# SensitiveX SubModelReader

**Status:** Initial GoldSrc v10 SubModel descriptor reader and tests added; full-project CMake/CTest execution pending.

## Scope

SubModelReader decodes `mstudiomodel_t` descriptors referenced by BodyPartReader. It validates the top-level record range and the arrays directly referenced by each submodel. It does not yet decode mesh records, vertex values, normal values, or triangle command streams.

## Submodel record layout

The 112-byte v10 descriptor contains:

- `name[64]`
- `unused_type` (int32)
- `unused_bounding_radius` (float32)
- `num_meshes`, `mesh_index`
- `num_vertices`, `vertex_info_index`, `vertex_index`
- `num_normals`, `normal_info_index`, `normal_index`
- `blend_vertex_info_index`, `blend_normal_info_index`

The fields retained as unused/reserved are preserved rather than assigned new semantics.

## Array range validation

For nonzero counts, the reader validates:
- Mesh descriptors: 20 bytes each.
- Vertex bone-info entries: 1 byte each.
- Vertex positions: 12 bytes each (three float32 values).
- Normal bone-info entries: 1 byte each.
- Normal vectors: 12 bytes each.

All offsets are file-relative. Multiplication and subtraction-based range checks are performed before any array is exposed. A zero count does not require a usable data offset.

Blend-info offsets are preserved but not interpreted yet; their semantics and associated data layouts require separate verification before validation or decoding is added.

## Safety

- Rejects a declared file length that is smaller than the GoldSrc header or larger than the supplied input span.
- Rejects negative submodel, mesh, vertex, and normal counts.
- Validates the full array of submodel records before decoding.
- Uses bounded ByteReader reads; it does not cast raw bytes to a C++ struct.
- Clears partial output after a fatal record or range error.
- Does not modify input bytes.

## API

`read_studio_sub_models_v10(file_data, declared_file_length, body_parts)` returns decoded descriptors or a structured SubModelReadError.

## Tests

Generated fixtures cover valid decoding, negative counts, out-of-range mesh and vertex arrays, truncated submodel records, short input, and an empty submodel list.

## Next step

Implement MeshReader to decode `mstudiomesh_t` records and validate their triangle-command ranges before decoding triangle commands.
