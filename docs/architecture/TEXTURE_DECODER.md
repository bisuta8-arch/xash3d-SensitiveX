# SensitiveX TextureDecoder

**Status:** Initial implementation  
**Input:** GoldSrc Studio Model v10 indexed textures  
**Output:** CPU-side RGBA8 pixels

## Purpose

TextureDecoder converts indexed pixels and the 256-entry RGB palette produced by TextureReader into RGBA8 pixels. It is independent of UI and graphics APIs.

## Palette conversion

For every source pixel index, the decoder looks up the corresponding three RGB bytes in the texture palette and writes one RGBA8 pixel.

- RGB values are copied without color-space conversion.
- Non-masked textures receive alpha 255 for every pixel.
- Textures with STUDIO_NF_MASKED (0x0040) receive alpha 0 for palette index 255; all other indices receive alpha 255.
- Original texture flags and dimensions are preserved.

The masked flag value is defined by FWGS's GoldSrc studio format header. The decoder preserves palette RGB values even for transparent pixels so the source color remains inspectable.

## Validation

- Requires positive width and height.
- Checks dimension multiplication and RGBA output-size overflow.
- Requires indexed pixel count to equal width × height.
- Returns structured errors and clears partial output on failure.
- Does not modify source texture data.

## API

decode_studio_textures_v10(textures)

## Deferred work

- Preview widget and zoom/pan.
- Texture editing buffers and undo/redo.
- Export to PNG/TGA and replacement in MDL.
- Renderer-specific alpha-test behavior and advanced texture flags.
