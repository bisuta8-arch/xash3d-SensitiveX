#include "model/vertex_reader.hpp"

#include "foundation/byte_reader.hpp"
#include "model/studio_header.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>

namespace sx::model {
namespace {

bool valid_range(std::int32_t count, std::int32_t info_offset, std::int32_t data_offset,
                 std::uint64_t file_length) noexcept {
    if (count < 0 || info_offset < 0 || data_offset < 0) return false;
    if (count == 0) return true;
    const auto n = static_cast<std::uint64_t>(count);
    const auto info = static_cast<std::uint64_t>(info_offset);
    const auto data = static_cast<std::uint64_t>(data_offset);
    if (info < kStudioHeaderV10Size || data < kStudioHeaderV10Size
        || info > file_length || data > file_length) return false;
    return n <= file_length - info && n <= (file_length - data) / kStudioVector3V10Size;
}

} // namespace

VertexReadResult read_studio_vertices_v10(std::span<const std::byte> file_data,
    std::int32_t declared_file_length, std::int32_t num_bones,
    const StudioSubModelV10& sub_model) {
    VertexReadResult result{};
    if (declared_file_length < static_cast<std::int32_t>(kStudioHeaderV10Size)
        || num_bones < 0 || sub_model.num_vertices < 0) {
        result.error = GeometryReadError::InvalidCount; return result;
    }
    const auto length = static_cast<std::uint64_t>(declared_file_length);
    if (length > file_data.size()) { result.error = GeometryReadError::FileTooSmall; return result; }
    if (!valid_range(sub_model.num_vertices, sub_model.vertex_info_index,
                     sub_model.vertex_index, length)) {
        result.error = (sub_model.vertex_info_index < 0 || sub_model.vertex_index < 0)
            ? GeometryReadError::InvalidOffset : GeometryReadError::InvalidRange;
        return result;
    }
    try { result.vertices.reserve(static_cast<std::size_t>(sub_model.num_vertices)); }
    catch (const std::bad_alloc&) { result.error = GeometryReadError::AllocationFailure; return result; }

    for (std::int32_t i=0; i<sub_model.num_vertices; ++i) {
        const auto info_at=static_cast<std::size_t>(sub_model.vertex_info_index)+static_cast<std::size_t>(i);
        const auto vec_at=static_cast<std::size_t>(sub_model.vertex_index)
            +static_cast<std::size_t>(i)*static_cast<std::size_t>(kStudioVector3V10Size);
        sx::foundation::ByteReader info_reader{file_data.subspan(info_at,1)};
        sx::foundation::ByteReader vec_reader{file_data.subspan(vec_at,12)};
        const auto bone=info_reader.read_u8();
        const auto x=vec_reader.read_f32_le(); const auto y=vec_reader.read_f32_le();
        const auto z=vec_reader.read_f32_le();
        if (!bone || !x || !y || !z) {
            result.error=GeometryReadError::InvalidRange; result.vertices.clear(); return result;
        }
        if (bone.value >= num_bones) {
            result.error=GeometryReadError::InvalidBoneIndex; result.vertices.clear(); return result;
        }
        if (!std::isfinite(x.value) || !std::isfinite(y.value) || !std::isfinite(z.value)) {
            result.error=GeometryReadError::NonFiniteCoordinate; result.vertices.clear(); return result;
        }
        try { result.vertices.push_back({bone.value,{x.value,y.value,z.value}}); }
        catch (const std::bad_alloc&) {
            result.error=GeometryReadError::AllocationFailure; result.vertices.clear(); return result;
        }
    }
    return result;
}

} // namespace sx::model
