#pragma once
#include <cstdint>
namespace sx::model {
struct StudioMeshV10 {
    std::int32_t num_triangles{};
    std::int32_t triangle_index{};
    std::int32_t skin_reference{};
    std::int32_t num_normals{};
    std::int32_t normal_index{};
};
} // namespace sx::model
