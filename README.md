# SensitiveX

**A multi-platform GoldSrc model viewer and texture editing toolkit.**

SensitiveX is an independent project built on the technical foundation of [Xash3D FWGS](https://github.com/FWGS/xash3d-fwgs). Its goal is to provide a modern workspace for viewing, inspecting, and working with Half-Life (GoldSrc) models and their textures.

The project develops its own architecture while selectively adopting reviewed improvements from Xash3D FWGS. Planned platforms are Windows, Linux, and Android.

> **Project status:** Early architectural development. Roadmap items describe planned functionality, not completed features.

## Vision

SensitiveX aims to combine:
- 3D Model Viewer;
- Texture Editor;
- Model Inspector;
- animation and sequence preview;
- skin-family management;
- lighting and rendering preview;
- export tools for supported model and texture data.

The initial format target is Half-Life GoldSrc Studio Model `.mdl`, version 10 (`IDST`).

## Technology

- **Language:** C++20
- **Build system:** CMake
- **Initial model format:** GoldSrc Studio Model v10
- **Planned platforms:** Windows, Linux, Android

CMake is the single approved build system for new SensitiveX modules. Waf is not part of the current build plan.

## Current Model System Progress

| Component | Responsibility | Status |
|---|---|---|
| ByteReader | Bounded little-endian binary reads | Source and tests added |
| HeaderReader | GoldSrc v10 header decoding | Source and tests added |
| SectionDirectory | Top-level section range validation | Source and tests added |
| SectionReader | GoldSrc bone record decoding | Source and tests added |
| BoneHierarchyValidator | Parent validation, cycle detection, root and traversal order | Source and tests added |
| BodyPartReader | Body-part descriptors and nested SubModel range validation | Source and tests added |
| SubModelReader | Submodel descriptors and mesh/vertex/normal range validation | Source and tests added |
| MeshReader | Mesh descriptors, skin references and triangle stream start validation | Source and tests added |
| TriangleCommandReader | Variable-length triangle strip/fan command decoding and index validation | Source and tests added |
| VertexReader | Vertex bone indices and position vectors | Source and tests added |
| NormalReader | Normal bone indices and direction vectors | Source and tests added |
| GeometryAssembler | Expands strip/fan commands into render-ready CPU triangles | Source and tests added |
| TextureReader | Texture descriptors, indexed pixels, and RGB palettes | Source and tests added |
| TextureDecoder | Indexed palette conversion to CPU-side RGBA8 pixels | Source and tests added |
| Texture Editor Core | RGBA document, edit buffer, pixel operations, undo/redo | Source and tests added |
| Brush Engine | Circular/square stamps, opacity, eraser, atomic undo step | Source and tests added |
| Selection System | Rectangle mask, invert, clear, move, brush clipping | Source and tests added |
| Brush Engine | Circular/square stamps, opacity, eraser, atomic undo step | Source and tests added |
| Sequence reader | Sequence and animation data | Planned |

**Validation note:** CMake targets and CTest entries are registered, but a complete local CMake build and test run has not yet been verified.

## Architecture

SensitiveX follows an independent architecture with selective Xash3D FWGS integration. Parsing, validation, rendering, texture editing, platform services, and UI are kept separate. Upstream changes are reviewed and tested before adoption.

## Development Priorities

1. Build the current CMake project and run all registered tests.
2. Assemble decoded vertices, normals, and triangle commands into CPU geometry.
3. Connect decoded GoldSrc textures to TextureDocument.
4. Add rectangle selection and selection-aware editing.
5. Add image import/export and bounded undo history.
6. Build the desktop and Android Texture Editor UI.

## Repository Structure

The repository will evolve toward modular subsystems under `engine/`, applications under `applications/`, documentation under `docs/`, and tests under `tests/`. The exact layout will follow implementation.

## License

See [LICENSE](LICENSE) for licensing information.

---

**SensitiveX — Explore Models. Understand Textures. Build Your Workflow.**
