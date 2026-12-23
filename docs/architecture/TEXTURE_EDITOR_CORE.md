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

## Selection System

`TextureSelection` maintains a pixel mask independent of image pixels. It supports clipped rectangular selection, select-all, inversion, clearing, and moving selected contents. Moving creates one undo step in `TextureEditBuffer`, moves the selection mask with the pixels, clears source pixels to transparent, and clips destinations at texture edges. Brush stamps can optionally receive a selection and will paint only inside it.

## Current limitations

This is a CPU-side editing foundation, not yet a graphical editor. There are no layers, zoom/pan, or MDL write-back. PNG and TGA codecs are not implemented yet. Undo/redo currently stores full image snapshots and will later need memory limits or command/delta-based history for large images.

## Next steps

1. Add a bounded history memory policy.
2. Add rectangle selection and selection-aware editing.
1. Add PNG and TGA codecs behind the shared Image I/O API.
2. Add broader malformed-file and compatibility tests for BMP.
3. Connect decoded GoldSrc textures to TextureDocument.
4. Build the desktop and Android editor UI.
