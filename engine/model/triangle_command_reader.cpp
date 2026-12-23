#include "model/triangle_command_reader.hpp"

#include "foundation/byte_reader.hpp"
#include "model/studio_header.hpp"

#include <cstddef>
#include <cstdint>
#include <new>
#include <utility>

namespace sx::model {

TriangleCommandReadResult read_studio_triangle_commands_v10(
    std::span<const std::byte> file_data,
    std::int32_t declared_file_length,
    std::int32_t triangle_offset,
    std::int32_t expected_triangles,
    std::int32_t num_vertices,
    std::int32_t num_normals)
{
    TriangleCommandReadResult result{};

    if (declared_file_length < static_cast<std::int32_t>(kStudioHeaderV10Size)
        || expected_triangles < 0 || num_vertices < 0 || num_normals < 0) {
        result.error = TriangleCommandReadError::InvalidFileLength;
        return result;
    }

    const auto file_length = static_cast<std::size_t>(declared_file_length);
    if (file_length > file_data.size()) {
        result.error = TriangleCommandReadError::FileTooSmall;
        return result;
    }

    if (expected_triangles == 0) {
        return result;
    }

    if (triangle_offset < static_cast<std::int32_t>(kStudioHeaderV10Size)
        || static_cast<std::size_t>(triangle_offset) > file_length
        || file_length - static_cast<std::size_t>(triangle_offset) < 2) {
        result.error = TriangleCommandReadError::InvalidTriangleOffset;
        return result;
    }

    sx::foundation::ByteReader reader{file_data.subspan(
        static_cast<std::size_t>(triangle_offset),
        file_length - static_cast<std::size_t>(triangle_offset))};

    bool terminated = false;
    while (!reader.at_end()) {
        const auto command = reader.read_i16_le();
        if (!command) {
            result.error = TriangleCommandReadError::TruncatedCommand;
            result.groups.clear();
            return result;
        }

        if (command.value == 0) {
            terminated = true;
            result.bytes_consumed = reader.position();
            break;
        }

        const std::int32_t signed_count = command.value;
        const std::int32_t vertex_count = signed_count < 0 ? -signed_count : signed_count;
        if (vertex_count < 3) {
            result.error = TriangleCommandReadError::InvalidGroupSize;
            result.groups.clear();
            return result;
        }

        TriangleCommandGroupV10 group{};
        group.type = signed_count < 0 ? TriangleGroupType::Fan : TriangleGroupType::Strip;

        try {
            group.vertices.reserve(static_cast<std::size_t>(vertex_count));
        } catch (const std::bad_alloc&) {
            result.error = TriangleCommandReadError::AllocationFailure;
            result.groups.clear();
            return result;
        }

        for (std::int32_t i = 0; i < vertex_count; ++i) {
            const auto vertex = reader.read_i16_le();
            const auto normal = reader.read_i16_le();
            const auto s = reader.read_i16_le();
            const auto t = reader.read_i16_le();

            if (!vertex || !normal || !s || !t) {
                result.error = TriangleCommandReadError::TruncatedCommand;
                result.groups.clear();
                return result;
            }
            if (vertex.value < 0 || vertex.value >= num_vertices) {
                result.error = TriangleCommandReadError::InvalidVertexIndex;
                result.groups.clear();
                return result;
            }
            if (normal.value < 0 || normal.value >= num_normals) {
                result.error = TriangleCommandReadError::InvalidNormalIndex;
                result.groups.clear();
                return result;
            }

            try {
                group.vertices.push_back({vertex.value, normal.value, s.value, t.value});
            } catch (const std::bad_alloc&) {
                result.error = TriangleCommandReadError::AllocationFailure;
                result.groups.clear();
                return result;
            }
        }

        result.triangle_count += static_cast<std::uint64_t>(vertex_count - 2);
        try {
            result.groups.push_back(std::move(group));
        } catch (const std::bad_alloc&) {
            result.error = TriangleCommandReadError::AllocationFailure;
            result.groups.clear();
            return result;
        }
    }

    if (!terminated) {
        result.error = TriangleCommandReadError::MissingTerminator;
        result.groups.clear();
        return result;
    }

    if (result.triangle_count != static_cast<std::uint64_t>(expected_triangles)) {
        result.error = TriangleCommandReadError::TriangleCountMismatch;
        result.groups.clear();
        result.triangle_count = 0;
        return result;
    }

    return result;
}

} // namespace sx::model
