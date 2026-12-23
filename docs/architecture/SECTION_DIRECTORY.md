# SensitiveX SectionDirectory
**Status:** Initial implementation added; local CMake/CTest execution pending.
**Format:** GoldSrc Studio Model v10 (IDST).

## Purpose
SectionDirectory turns top-level count/offset pairs from StudioHeaderV10 into bounded byte ranges. It checks the complete record array, not merely the first byte at its offset. It performs no record decoding, allocation, file I/O, or graphics work.

## Checked top-level sections
| Section | Record size / rule |
|---|---:|
| Bones | 112 bytes |
| Bone controllers | 24 bytes |
| Hitboxes | 32 bytes |
| Sequence descriptors | 176 bytes |
| Sequence groups | 104 bytes |
| Texture descriptors | 80 bytes |
| Skin table | num_skin_refs × num_skin_families × 2 bytes |
| Body parts | 76 bytes |
| Attachments | 88 bytes |
| Transition graph | num_transitions × num_transitions bytes |

Sizes were calculated from fixed-width field layouts in the reviewed FWGS engine/studio.h. SensitiveX does not include or cast to upstream C structs.

## Safety rules
- Reject negative counts and offsets.
- Empty sections do not produce ranges.
- Non-empty sections must start at or after the 244-byte header.
- Check multiplication before calculating byte sizes.
- Validate with size <= file_length - offset after checking offset, avoiding overflow in offset + size.
- Do not allocate memory from file-provided counts.
- Do not reject overlaps at this stage; nested/shared data needs format-specific relationship rules.
- Texture payloads, nested body-part model arrays, and animation data require separate nested readers.

## API
build_section_directory(const StudioHeaderV10&) returns a fixed-capacity SectionDirectory containing up to ten ranges or a structured error.

## Tests
Initial tests cover empty directories, fixed-size arrays, skin table sizing, transition matrix sizing, truncated records, offsets inside the header, negative empty offsets, invalid header length, and oversized skin tables.

## Limitations
Nested offsets, record-internal references, texture payloads, sequence-group companions, and overlap semantics are not validated here. These belong to later SectionReader and CrossReferenceValidator stages.
