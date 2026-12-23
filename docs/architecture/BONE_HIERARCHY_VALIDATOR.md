# SensitiveX BoneHierarchyValidator

**Status:** Initial iterative bone-hierarchy validation source and tests added; local CMake/CTest execution pending.

## Purpose

BoneHierarchyValidator validates decoded GoldSrc v10 bone parent relationships. It is separate from binary parsing: SectionReader decodes records, while this component checks the complete hierarchy and prepares a safe parent-before-child traversal order.

## Validation rules

- Parent value -1 identifies a root bone.
- Any other parent must be a valid bone index.
- A bone cannot be its own parent.
- Parent chains must not contain cycles.
- Multiple root bones are accepted; this validator does not impose a single-root assumption.
- The input bone records are never modified.

## Output

A successful BoneHierarchy contains:

- `roots`: source indices of every root bone;
- `parent_first_order`: every source index exactly once, with each parent before its children.

The order is derived from parent relationships and does not require the source records to be stored parent-first.

## Safety

Traversal is iterative rather than recursive, avoiding call-stack growth on deeply nested or malformed models. The validator checks parent indices before following them and reports allocation failure through a structured error.

## API

`validate_bone_hierarchy(const std::vector<StudioBoneV10>& bones)` returns a BoneHierarchy with one of:

- `None`
- `TooManyBones`
- `InvalidParent`
- `CycleDetected`
- `AllocationFailure`

## Tests

Generated tests cover an empty hierarchy, one root, multiple roots, a child stored before its parent, out-of-range and self-parent references, a two-bone cycle, and a longer cycle.

## Next step

Decode GoldSrc body-part records and their nested submodel arrays, then validate their offsets and references before decoding geometry.
