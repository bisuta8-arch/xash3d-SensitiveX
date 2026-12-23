# SensitiveX SkinFamilyReader

**Status:** Initial implementation  
**Format:** GoldSrc Studio Model v10 (IDST)

## Purpose

Reads the skin-family table from the main MDL file. The table is family-major and contains num_skin_families × num_skin_refs signed 16-bit texture-slot references.

## Output

The result stores the table as a flat array. family(index) exposes one family's num_skin_refs entries without copying. Texture slot values are returned as unsigned 16-bit indices after validation.

## Validation

- Rejects negative counts and invalid declared file lengths.
- Accepts an empty table when either dimension is zero.
- Checks the table offset and complete byte range using checked 64-bit arithmetic.
- Rejects negative or out-of-range texture-slot references.
- Bounds allocations and reports allocation failures.
- Does not modify source bytes.

## API

read_studio_skin_families_v10(file_data, header)

The reader is independent of UI, rendering, and texture editing. Mesh descriptors use skin-reference indices; the skin-family table maps those references to actual texture slots.
