#pragma once

#include "model/studio_geometry.hpp"
#include "model/studio_sub_model.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace sx::model {

enum class GeometryReadError : std::uint8_t {
    None = 0,
    InvalidFileLength,
    FileTooSmall,
    InvalidCount,
    InvalidOffset,
    InvalidRange,
    InvalidBoneIndex,
    NonFiniteCoordinate,
    AllocationFailure
};

struct VertexReadResult {
    std::vector<StudioVertexV10> vertices{};
    GeometryReadError error{GeometryReadError::None};
    [[nodiscard]] bool has_value() const noexcept { return error == GeometryReadError::None; }
    [[nodiscard]] explicit operator bool() const noexcept { return has_value(); }
};

[[nodiscard]] VertexReadResult read_studio_vertices_v10(
    std::span<const std::byte> file_data,
    std::int32_t declared_file_length,
    std::int32_t num_bones,
    const StudioSubModelV10& sub_model);

} // namespace sx::model
