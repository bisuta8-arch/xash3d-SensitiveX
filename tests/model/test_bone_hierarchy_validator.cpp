#include "model/bone_hierarchy_validator.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace {

using namespace sx::model;

StudioBoneV10 bone(std::int32_t parent)
{
    StudioBoneV10 value{};
    value.parent = parent;
    return value;
}

bool accepts_single_root()
{
    const std::vector<StudioBoneV10> bones{bone(-1)};
    const auto result = validate_bone_hierarchy(bones);
    return result && result.roots.size() == 1 && result.roots[0] == 0
        && result.parent_first_order.size() == 1
        && result.parent_first_order[0] == 0;
}

bool orders_parent_before_child()
{
    // Deliberately place the child before its parent in the source array.
    const std::vector<StudioBoneV10> bones{
        bone(1), bone(-1), bone(1), bone(2)
    };
    const auto result = validate_bone_hierarchy(bones);
    if (!result || result.roots.size() != 1 || result.roots[0] != 1
        || result.parent_first_order.size() != bones.size()) {
        return false;
    }

    std::vector<std::size_t> position(bones.size());
    for (std::size_t i = 0; i < result.parent_first_order.size(); ++i) {
        position[result.parent_first_order[i]] = i;
    }

    for (std::size_t i = 0; i < bones.size(); ++i) {
        if (bones[i].parent >= 0
            && position[static_cast<std::size_t>(bones[i].parent)] >= position[i]) {
            return false;
        }
    }
    return true;
}

bool accepts_multiple_roots()
{
    const std::vector<StudioBoneV10> bones{
        bone(-1), bone(0), bone(-1), bone(2)
    };
    const auto result = validate_bone_hierarchy(bones);
    return result && result.roots.size() == 2
        && result.roots[0] == 0 && result.roots[1] == 2
        && result.parent_first_order.size() == bones.size();
}

bool rejects_out_of_range_parent()
{
    const std::vector<StudioBoneV10> bones{bone(1)};
    const auto result = validate_bone_hierarchy(bones);
    return !result && result.error == BoneHierarchyError::InvalidParent;
}

bool rejects_self_parent()
{
    const std::vector<StudioBoneV10> bones{bone(0)};
    const auto result = validate_bone_hierarchy(bones);
    return !result && result.error == BoneHierarchyError::InvalidParent;
}

bool detects_two_bone_cycle()
{
    const std::vector<StudioBoneV10> bones{bone(1), bone(0)};
    const auto result = validate_bone_hierarchy(bones);
    return !result && result.error == BoneHierarchyError::CycleDetected;
}

bool detects_longer_cycle()
{
    const std::vector<StudioBoneV10> bones{
        bone(1), bone(2), bone(0), bone(-1)
    };
    const auto result = validate_bone_hierarchy(bones);
    return !result && result.error == BoneHierarchyError::CycleDetected;
}

bool accepts_empty_hierarchy()
{
    const std::vector<StudioBoneV10> bones{};
    const auto result = validate_bone_hierarchy(bones);
    return result && result.roots.empty()
        && result.parent_first_order.empty();
}

} // namespace

int main()
{
    return accepts_single_root()
        && orders_parent_before_child()
        && accepts_multiple_roots()
        && rejects_out_of_range_parent()
        && rejects_self_parent()
        && detects_two_bone_cycle()
        && detects_longer_cycle()
        && accepts_empty_hierarchy()
        ? 0 : 1;
}
