#pragma once

#include <cstdint>

namespace sx::model {

inline constexpr std::uint64_t kStudioSubModelV10Size = 112;
inline constexpr std::uint64_t kStudioMeshV10Size = 20;
inline constexpr std::uint64_t kStudioVector3V10Size = 12;
inline constexpr std::uint64_t kStudioBoneInfoV10Size = 1;

struct StudioSubModelV10 {
    char name[64]{};
    std::int32_t unused_type{};
    float unused_bounding_radius{};
    std::int32_t num_meshes{};
    std::int32_t mesh_index{};
    std::int32_t num_vertices{};
    std::int32_t vertex_info_index{};
    std::int32_t vertex_index{};
    std::int32_t num_normals{};
    std::int32_t normal_info_index{};
    std::int32_t normal_index{};
    std::int32_t blend_vertex_info_index{};
    std::int32_t blend_normal_info_index{};
};

} // namespace sx::model
