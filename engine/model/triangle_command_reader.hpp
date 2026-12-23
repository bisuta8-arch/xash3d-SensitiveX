#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace sx::model {

enum class TriangleGroupType : std::uint8_t {
    Strip = 0,
    Fan
};

struct StudioTriangleVertexV10 {
    std::int16_t vertex_index{};
    std::int16_t normal_index{};
    std::int16_t s{};
    std::int16_t t{};
};

struct TriangleCommandGroupV10 {
    TriangleGroupType type{TriangleGroupType::Strip};
    std::vector<StudioTriangleVertexV10> vertices{};
};

enum class TriangleCommandReadError : std::uint8_t {
    None = 0,
    InvalidFileLength,
    FileTooSmall,
    InvalidTriangleOffset,
    TruncatedCommand,
    InvalidGroupSize,
    InvalidVertexIndex,
    InvalidNormalIndex,
    MissingTerminator,
    TriangleCountMismatch,
    AllocationFailure
};

struct TriangleCommandReadResult {
    std::vector<TriangleCommandGroupV10> groups{};
    std::uint64_t triangle_count{};
    std::size_t bytes_consumed{};
    TriangleCommandReadError error{TriangleCommandReadError::None};

    [[nodiscard]] bool has_value() const noexcept {
        return error == TriangleCommandReadError::None;
    }

    [[nodiscard]] explicit operator bool() const noexcept {
        return has_value();
    }
};

// Decodes one mesh's signed strip/fan command stream, including its zero terminator.
[[nodiscard]] TriangleCommandReadResult read_studio_triangle_commands_v10(
    std::span<const std::byte> file_data,
    std::int32_t declared_file_length,
    std::int32_t triangle_offset,
    std::int32_t expected_triangles,
    std::int32_t num_vertices,
    std::int32_t num_normals);

} // namespace sx::model
