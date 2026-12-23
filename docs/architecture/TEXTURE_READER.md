# SensitiveX TextureReader

**Status:** Initial implementation  
**Format:** GoldSrc Studio Model v10 (IDST)

## Texture descriptor

The classic v10 texture descriptor is 80 bytes:
- name: 64 bytes
- flags: uint32
- width: int32
- height: int32
- image data index: int32

The image data index is relative to the beginning of the MDL file. FWGS's MDL texture decoder treats it as a byte offset from the studio texture header base (the start of the model buffer).

## Embedded image layout

For the classic indexed texture payload:
1. width × height bytes of palette indices;
2. 256 RGB palette entries (768 bytes).

The reader preserves palette bytes in RGB order and leaves pixel indices unchanged. It does not yet convert pixels to RGBA or apply render-specific masked transparency rules.

## Validation

- Validates the top-level texture descriptor range.
- Requires positive dimensions and a valid data offset.
- Uses checked 64-bit dimension multiplication.
- Checks the full pixel and palette ranges against the declared file length.
- Returns structured errors and clears partial texture results after a failure.
- Does not modify source bytes.

## API

read_studio_textures_v10(file_data, declared_file_length, header, directory)

## Deferred work

- Convert indexed pixels to RGBA.
- Implement GoldSrc masked texture transparency behavior.
- Add texture preview and editing buffers.
- Add texture replacement/export while preserving original model data.
