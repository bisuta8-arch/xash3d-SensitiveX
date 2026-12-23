# Studio software renderer (MDL v10)

`StudioSoftwareRendererV10` is the first executable rendering backend for SensitiveX. It is a dependency-free CPU reference renderer that consumes `StudioModelDocument` render batches and `StudioOrbitCameraV10`.

The renderer currently provides:
- perspective camera projection using the orbit camera;
- triangle rasterization with a depth buffer;
- perspective-correct UV interpolation;
- nearest-neighbour sampling of GoldSrc indexed textures and their 256-color RGB palettes;
- repeat addressing for UV coordinates;
- configurable clear color, field of view, and clipping planes.

The public entry point is `render_studio_model_software_v10` in `model/studio_software_renderer.hpp`. It returns an RGBA frame or a typed validation/allocation error.

This is a CPU reference backend, not yet the final interactive viewport. It intentionally has no window system or GPU dependency. Near-plane-crossing triangles are currently skipped rather than clipped, and lighting, transparency, skeletal animation, and GUI integration remain future work.
