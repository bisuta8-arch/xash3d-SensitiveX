# SensitiveX GeometryAssembler

**Status:** Initial implementation  
**Format:** GoldSrc Studio Model v10 (IDST)

## Purpose

GeometryAssembler joins decoded vertex and normal arrays with the parsed triangle command stream for one SubModel. It produces expanded triangles suitable for a later CPU-side Model Viewer upload stage.

## Input boundary

The caller supplies the mesh descriptor span belonging to one SubModel, that SubModel's decoded vertex and normal arrays, and exactly one successful TriangleCommandReadResult per mesh in matching order.

This per-SubModel boundary is deliberate: MeshReader currently returns a flat mesh list, so callers must retain the SubModel-to-mesh span association while traversing body parts.

## Output

Each output triangle contains three render vertices. Each render vertex preserves source position and normal, vertex and normal bone indices, and original signed, unnormalized S/T texture coordinates. Each triangle retains its local mesh index.

Texture normalization, skin selection, bone transforms, GPU buffers, and draw batching belong to later stages.

## Topology

- Triangle strips are expanded with alternating winding.
- Triangle fans use the first command vertex as the shared center.
- The resulting triangle count must match each mesh descriptor's numtris.

## Validation

The assembler verifies mesh/command cardinality, successful command parsing, triangle counts, group types, and vertex/normal references. It returns structured errors and does not mutate input data.

## API

assemble_studio_geometry_v10(meshes, vertices, normals, command_streams)

The API handles one SubModel at a time and remains independent of graphics APIs.
