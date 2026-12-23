#pragma once

#include "model/studio_geometry.hpp"
#include "model/studio_sub_model.hpp"
#include "model/vertex_reader.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace sx::model {

struct NormalReadResult {
    std::vector<StudioNormalV10> normals{};
    GeometryReadError error{GeometryReadError::None};
    [[nodiscard]] bool has_value() const noexcept { return error == GeometryReadError::None; }
    [[nodiscard]] explicit operator bool() const noexcept { return has_value(); }
};

[[nodiscard]] NormalReadResult read_studio_normals_v10(
    std::span<const std::byte> file_data,
    std::int32_t declared_file_length,
    std::int32_t num_bones,
    const StudioSubModelV10& sub_model);

} // namespace sx::model
