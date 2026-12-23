# SensitiveX Texture Editor Core

**Status:** Initial CPU-side editing core  
**Scope:** In-memory RGBA texture documents and non-destructive working buffers

## Components

- **TextureDocument** stores the source name, flags, dimensions, and original RGBA pixels.
- **TextureEditBuffer** owns a working copy and leaves the original document unchanged.
- **TextureOperations** are currently exposed as buffer operations: set pixel, fill, exact RGBA color replacement, and horizontal flip.
- **Undo/Redo** stores pixel snapshots. A new edit clears the redo history.

## Safety

A document is valid only when width and height are positive and the pixel count equals width × height. Pixel coordinates are bounds-checked. Operations build a replacement buffer before committing, so a failed allocation does not partially modify the current image.

## Brush Engine

`BrushEngine` applies one atomic stamp to a `TextureEditBuffer`. It supports circular and square footprints, configurable diameter (1–256 pixels), opacity, source-over RGBA painting, and erasing by reducing destination alpha. Each changed stamp creates one undo step; stamps clipped entirely outside the image are no-ops.

## Current limitations

This is a CPU-side editing foundation, not yet a graphical editor. There is no brush engine, selection system, layers, zoom/pan, file import/export, or MDL write-back. Undo/redo currently stores full image snapshots and will later need memory limits or command/delta-based history for large images.

## Next steps

1. Add a bounded history memory policy.
2. Add rectangle and line operations plus a brush abstraction.
3. Add PNG/TGA import and export through a separate image I/O layer.
4. Connect decoded GoldSrc textures to TextureDocument.
5. Build the desktop and Android editor UI.
