#include "model/sub_model_reader.hpp"

#include "foundation/byte_reader.hpp"
#include "model/studio_header.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>

namespace sx::model {
namespace {

bool range_fits(std::uint64_t offset, std::uint64_t count,
                std::uint64_t element_size, std::uint64_t file_length) noexcept {
    if (offset < kStudioHeaderV10Size || offset > file_length) {
        return false;
    }
    if (element_size != 0
        && count > std::numeric_limits<std::uint64_t>::max() / element_size) {
        return false;
    }
    const std::uint64_t bytes = count * element_size;
    return bytes <= file_length - offset;
}

bool read_sub_model(
    sx::foundation::ByteReader& reader,
    StudioSubModelV10& model) noexcept
{
    const auto name = reader.read_bytes(64);
    const auto unused_type = reader.read_i32_le();
    const auto unused_radius = reader.read_f32_le();
    const auto num_meshes = reader.read_i32_le();
    const auto mesh_index = reader.read_i32_le();
    const auto num_vertices = reader.read_i32_le();
    const auto vertex_info_index = reader.read_i32_le();
    const auto vertex_index = reader.read_i32_le();
    const auto num_normals = reader.read_i32_le();
    const auto normal_info_index = reader.read_i32_le();
    const auto normal_index = reader.read_i32_le();
    const auto blend_vertex_info_index = reader.read_i32_le();
    const auto blend_normal_info_index = reader.read_i32_le();

    if (!name || !unused_type || !unused_radius || !num_meshes || !mesh_index
        || !num_vertices || !vertex_info_index || !vertex_index || !num_normals
        || !normal_info_index || !normal_index || !blend_vertex_info_index
        || !blend_normal_info_index) {
        return false;
    }

    for (std::size_t i = 0; i < 64; ++i) {
        model.name[i] = static_cast<char>(
            std::to_integer<unsigned char>(name.value[i]));
    }

    model.unused_type = unused_type.value;
    model.unused_bounding_radius = unused_radius.value;
    model.num_meshes = num_meshes.value;
    model.mesh_index = mesh_index.value;
    model.num_vertices = num_vertices.value;
    model.vertex_info_index = vertex_info_index.value;
    model.vertex_index = vertex_index.value;
    model.num_normals = num_normals.value;
    model.normal_info_index = normal_info_index.value;
    model.normal_index = normal_index.value;
    model.blend_vertex_info_index = blend_vertex_info_index.value;
    model.blend_normal_info_index = blend_normal_info_index.value;
    return true;
}

bool validate_array(std::int32_t count, std::int32_t offset,
                    std::uint64_t element_size, std::uint64_t file_length) noexcept {
    if (count < 0 || offset < 0) {
        return false;
    }
    if (count == 0) {
        return true;
    }
    return range_fits(static_cast<std::uint64_t>(offset),
                      static_cast<std::uint64_t>(count), element_size, file_length);
}

} // namespace

SubModelReadResult read_studio_sub_models_v10(
    std::span<const std::byte> file_data,
    std::int32_t declared_file_length,
    std::span<const StudioBodyPartV10> body_parts)
{
    SubModelReadResult result{};

    if (declared_file_length < static_cast<std::int32_t>(kStudioHeaderV10Size)) {
        result.error = SubModelReadError::InvalidHeaderLength;
        return result;
    }

    const auto file_length = static_cast<std::uint64_t>(declared_file_length);
    if (file_length > file_data.size()) {
        result.error = SubModelReadError::FileTooSmall;
        return result;
    }

    std::uint64_t total_models = 0;
    for (const auto& body_part : body_parts) {
        if (body_part.num_models < 0) {
            result.error = SubModelReadError::InvalidBodyPart;
            return result;
        }
        if (body_part.num_models == 0) {
            continue;
        }
        if (body_part.model_index < static_cast<std::int32_t>(kStudioHeaderV10Size)) {
            result.error = SubModelReadError::InvalidSubModelOffset;
            return result;
        }

        const auto count = static_cast<std::uint64_t>(body_part.num_models);
        if (count > std::numeric_limits<std::uint64_t>::max() - total_models) {
            result.error = SubModelReadError::InvalidSubModelRange;
            return result;
        }
        if (!range_fits(static_cast<std::uint64_t>(body_part.model_index),
                        count, kStudioSubModelV10Size, file_length)) {
            result.error = SubModelReadError::InvalidSubModelRange;
            return result;
        }
        total_models += count;
    }

    if (total_models > static_cast<std::uint64_t>(
            std::numeric_limits<std::size_t>::max())) {
        result.error = SubModelReadError::AllocationFailure;
        return result;
    }

    try {
        result.sub_models.reserve(static_cast<std::size_t>(total_models));
    } catch (const std::bad_alloc&) {
        result.error = SubModelReadError::AllocationFailure;
        return result;
    }

    for (const auto& body_part : body_parts) {
        for (std::int32_t i = 0; i < body_part.num_models; ++i) {
            const auto model_offset = static_cast<std::uint64_t>(body_part.model_index)
                + static_cast<std::uint64_t>(i) * kStudioSubModelV10Size;
            sx::foundation::ByteReader reader{file_data.subspan(
                static_cast<std::size_t>(model_offset),
                static_cast<std::size_t>(kStudioSubModelV10Size))};

            StudioSubModelV10 model{};
            if (!read_sub_model(reader, model)) {
                result.error = SubModelReadError::InvalidRecord;
                result.sub_models.clear();
                return result;
            }

            if (model.num_meshes < 0 || model.num_vertices < 0 || model.num_normals < 0) {
                result.error = SubModelReadError::InvalidCount;
                result.sub_models.clear();
                return result;
            }

            if (!validate_array(model.num_meshes, model.mesh_index,
                                kStudioMeshV10Size, file_length)) {
                result.error = model.num_meshes > 0 && model.mesh_index < 0
                    ? SubModelReadError::InvalidArrayOffset
                    : SubModelReadError::InvalidArrayRange;
                result.sub_models.clear();
                return result;
            }

            if (!validate_array(model.num_vertices, model.vertex_info_index,
                                kStudioBoneInfoV10Size, file_length)
                || !validate_array(model.num_vertices, model.vertex_index,
                                   kStudioVector3V10Size, file_length)
                || !validate_array(model.num_normals, model.normal_info_index,
                                   kStudioBoneInfoV10Size, file_length)
                || !validate_array(model.num_normals, model.normal_index,
                                   kStudioVector3V10Size, file_length)) {
                result.error = SubModelReadError::InvalidArrayRange;
                result.sub_models.clear();
                return result;
            }

            try {
                result.sub_models.push_back(model);
            } catch (const std::bad_alloc&) {
                result.error = SubModelReadError::AllocationFailure;
                result.sub_models.clear();
                return result;
            }
        }
    }

    return result;
}

} // namespace sx::model
