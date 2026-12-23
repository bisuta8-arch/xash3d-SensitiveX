#include "model/mesh_reader.hpp"
#include "foundation/byte_reader.hpp"
#include "model/studio_header.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
namespace sx::model {
namespace {
bool range_fits(std::uint64_t offset, std::uint64_t count, std::uint64_t element_size,
                std::uint64_t file_length) noexcept {
    if (offset < kStudioHeaderV10Size || offset > file_length) return false;
    if (element_size != 0 && count > std::numeric_limits<std::uint64_t>::max() / element_size)
        return false;
    return count * element_size <= file_length - offset;
}
bool decode_mesh(sx::foundation::ByteReader& reader, StudioMeshV10& mesh) noexcept {
    const auto triangles = reader.read_i32_le();
    const auto triangle_index = reader.read_i32_le();
    const auto skin = reader.read_i32_le();
    const auto normals = reader.read_i32_le();
    const auto unused = reader.read_i32_le();
    if (!triangles || !triangle_index || !skin || !normals || !unused) return false;
    mesh = {triangles.value, triangle_index.value, skin.value, normals.value, unused.value};
    return true;
}
} // namespace
MeshReadResult read_studio_meshes_v10(std::span<const std::byte> file_data,
    std::int32_t declared_file_length, std::int32_t num_skin_references,
    std::span<const StudioSubModelV10> sub_models) {
    MeshReadResult result{};
    if (declared_file_length < static_cast<std::int32_t>(kStudioHeaderV10Size)
        || num_skin_references < 0) {
        result.error = MeshReadError::InvalidFileLength; return result;
    }
    const auto file_length = static_cast<std::uint64_t>(declared_file_length);
    if (file_length > file_data.size()) { result.error = MeshReadError::FileTooSmall; return result; }
    std::uint64_t total = 0;
    for (const auto& model : sub_models) {
        if (model.num_meshes < 0 || model.num_normals < 0 || model.num_vertices < 0) {
            result.error = MeshReadError::InvalidSubModel; return result;
        }
        if (model.num_meshes == 0) continue;
        if (model.mesh_index < static_cast<std::int32_t>(kStudioHeaderV10Size)) {
            result.error = MeshReadError::InvalidMeshOffset; return result;
        }
        const auto count = static_cast<std::uint64_t>(model.num_meshes);
        if (count > std::numeric_limits<std::uint64_t>::max() - total
            || !range_fits(static_cast<std::uint64_t>(model.mesh_index), count,
                           kStudioMeshV10Size, file_length)) {
            result.error = MeshReadError::InvalidMeshRange; return result;
        }
        total += count;
    }
    if (total > std::numeric_limits<std::size_t>::max()) {
        result.error = MeshReadError::AllocationFailure; return result;
    }
    try { result.meshes.reserve(static_cast<std::size_t>(total)); }
    catch (const std::bad_alloc&) { result.error = MeshReadError::AllocationFailure; return result; }
    for (const auto& model : sub_models) {
        for (std::int32_t i = 0; i < model.num_meshes; ++i) {
            const auto offset = static_cast<std::uint64_t>(model.mesh_index)
                + static_cast<std::uint64_t>(i) * kStudioMeshV10Size;
            sx::foundation::ByteReader reader{file_data.subspan(static_cast<std::size_t>(offset),
                static_cast<std::size_t>(kStudioMeshV10Size))};
            StudioMeshV10 mesh{};
            if (!decode_mesh(reader, mesh)) {
                result.error = MeshReadError::InvalidRecord; result.meshes.clear(); return result;
            }
            if (mesh.num_triangles < 0 || mesh.num_normals < 0
                || mesh.num_normals > model.num_normals || mesh.normal_index < 0
                || mesh.normal_index > model.num_normals
                || mesh.num_normals > model.num_normals - mesh.normal_index) {
                result.error = MeshReadError::InvalidCount; result.meshes.clear(); return result;
            }
            if (mesh.skin_reference < 0 || mesh.skin_reference >= num_skin_references) {
                result.error = MeshReadError::InvalidSkinReference; result.meshes.clear(); return result;
            }
            if (mesh.num_triangles > 0
                && (mesh.triangle_index < static_cast<std::int32_t>(kStudioHeaderV10Size)
                    || !range_fits(mesh.triangle_index < 0 ? 0U :
                        static_cast<std::uint64_t>(mesh.triangle_index), 1, 2, file_length))) {
                result.error = MeshReadError::InvalidTriangleOffset; result.meshes.clear(); return result;
            }
            try { result.meshes.push_back(mesh); }
            catch (const std::bad_alloc&) {
                result.error = MeshReadError::AllocationFailure; result.meshes.clear(); return result;
            }
        }
    }
    return result;
}
} // namespace sx::model
