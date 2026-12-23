#include "model/bone_hierarchy_validator.hpp"

#include <limits>
#include <new>

namespace sx::model {

BoneHierarchy validate_bone_hierarchy(
    const std::vector<StudioBoneV10>& bones)
{
    BoneHierarchy result{};

    if (bones.size() > static_cast<std::size_t>(
            std::numeric_limits<std::int32_t>::max())) {
        result.error = BoneHierarchyError::TooManyBones;
        return result;
    }

    try {
        result.roots.reserve(bones.size());
        result.parent_first_order.reserve(bones.size());

        // 0 = unseen, 1 = on the current traversal path, 2 = validated.
        std::vector<std::uint8_t> state(bones.size(), 0);
        std::vector<std::size_t> path;
        path.reserve(bones.size());

        for (std::size_t i = 0; i < bones.size(); ++i) {
            const std::int32_t parent = bones[i].parent;

            if (parent < -1
                || (parent >= 0
                    && static_cast<std::size_t>(parent) >= bones.size())
                || parent == static_cast<std::int32_t>(i)) {
                result.error = BoneHierarchyError::InvalidParent;
                result.roots.clear();
                result.parent_first_order.clear();
                return result;
            }

            if (parent == -1) {
                result.roots.push_back(i);
            }
        }

        for (std::size_t start = 0; start < bones.size(); ++start) {
            if (state[start] != 0) {
                continue;
            }

            path.clear();
            std::int32_t current = static_cast<std::int32_t>(start);

            while (current != -1) {
                const auto index = static_cast<std::size_t>(current);

                if (state[index] == 1) {
                    result.error = BoneHierarchyError::CycleDetected;
                    result.roots.clear();
                    result.parent_first_order.clear();
                    return result;
                }

                if (state[index] == 2) {
                    break;
                }

                state[index] = 1;
                path.push_back(index);
                current = bones[index].parent;
            }

            // Reverse the parent chain so parents precede their descendants.
            for (auto it = path.rbegin(); it != path.rend(); ++it) {
                state[*it] = 2;
                result.parent_first_order.push_back(*it);
            }
        }
    } catch (const std::bad_alloc&) {
        result.roots.clear();
        result.parent_first_order.clear();
        result.error = BoneHierarchyError::AllocationFailure;
    }

    return result;
}

} // namespace sx::model
