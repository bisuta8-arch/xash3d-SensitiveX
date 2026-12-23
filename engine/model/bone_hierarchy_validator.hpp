#pragma once

#include "model/studio_bone.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace sx::model {

enum class BoneHierarchyError : std::uint8_t {
    None = 0,
    TooManyBones,
    InvalidParent,
    CycleDetected,
    AllocationFailure
};

struct BoneHierarchy {
    // Indices of all bones whose parent is -1.
    std::vector<std::size_t> roots{};

    // Every bone index exactly once, with each parent before its children.
    std::vector<std::size_t> parent_first_order{};

    BoneHierarchyError error{BoneHierarchyError::None};

    [[nodiscard]] bool has_value() const noexcept {
        return error == BoneHierarchyError::None;
    }

    [[nodiscard]] explicit operator bool() const noexcept {
        return has_value();
    }
};

// Validates parent references and detects cycles without recursive traversal.
// Multiple root bones are allowed. The input records are not modified.
[[nodiscard]] BoneHierarchy validate_bone_hierarchy(
    const std::vector<StudioBoneV10>& bones);

} // namespace sx::model
