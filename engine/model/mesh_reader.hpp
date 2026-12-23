#pragma once
#include "model/studio_mesh.hpp"
#include "model/studio_sub_model.hpp"
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
namespace sx::model {
enum class MeshReadError : std::uint8_t {
    None = 0, InvalidFileLength, FileTooSmall, InvalidSubModel,
    InvalidMeshOffset, InvalidMeshRange, InvalidRecord, InvalidCount,
    InvalidSkinReference, InvalidTriangleOffset, AllocationFailure
};
struct MeshReadResult {
    std::vector<StudioMeshV10> meshes{};
    MeshReadError error{MeshReadError::None};
    [[nodiscard]] bool has_value() const noexcept { return error == MeshReadError::None; }
    [[nodiscard]] explicit operator bool() const noexcept { return has_value(); }
};
// Decodes fixed mesh descriptors; variable-length triangle commands are handled separately.
[[nodiscard]] MeshReadResult read_studio_meshes_v10(
    std::span<const std::byte> file_data, std::int32_t declared_file_length,
    std::int32_t num_skin_references, std::span<const StudioSubModelV10> sub_models);
} // namespace sx::model
