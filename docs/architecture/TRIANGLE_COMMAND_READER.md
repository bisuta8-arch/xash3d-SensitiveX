# SensitiveX TriangleCommandReader

**Status:** Initial implementation  
**Format:** GoldSrc Studio Model v10 (IDST)

## Purpose

TriangleCommandReader decodes the variable-length triangle command stream referenced by a mesh's triindex. It is independent of rendering and does not create GPU resources.

## Command format

Each command begins with a signed 16-bit little-endian vertex count:

- Positive count: triangle strip.
- Negative count: triangle fan.
- Zero: end of stream.

The absolute count is followed by that many 8-byte records. Each record contains four signed 16-bit values: vertex index, normal index, S texture coordinate, and T texture coordinate.

A group with N vertices contributes N - 2 triangles. The total derived triangle count must match the mesh's numtris value.

## Validation

- Checks declared file length and stream start offset.
- Bounds every command and vertex record through ByteReader.
- Requires each non-zero group to contain at least three vertices.
- Validates vertex and normal indices against the owning SubModel counts.
- Requires a zero terminator before the declared end of file.
- Checks the derived triangle total against numtris.
- Preserves signed S/T texture coordinates.
- Does not modify input bytes.

## API

read_studio_triangle_commands_v10(file_data, declared_file_length, triangle_offset, expected_triangles, num_vertices, num_normals)

The result contains decoded groups, derived triangle count, consumed byte count, or a structured TriangleCommandReadError.

## Deferred work

- Validate command streams against section-specific boundaries where format metadata provides them.
- Convert strip/fan groups into a normalized triangle index buffer for the renderer.
- Confirm winding and UV interpretation against reference GoldSrc models.
