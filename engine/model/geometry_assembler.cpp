#include "model/geometry_assembler.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
namespace sx::model {
namespace {
bool make_render_vertex(const StudioTriangleVertexV10& source,
    std::span<const StudioVertexV10> vertices,
    std::span<const StudioNormalV10> normals,
    std::size_t mesh_normal_count, std::size_t mesh_normal_base,
    StudioRenderVertexV10& output, GeometryAssemblyError& error) noexcept {
    if (source.vertex_index < 0 || static_cast<std::size_t>(source.vertex_index) >= vertices.size()) {
        error = GeometryAssemblyError::InvalidVertexIndex; return false;
    }
    if (source.normal_index < 0
        || static_cast<std::size_t>(source.normal_index) >= mesh_normal_count
        || mesh_normal_base > normals.size()
        || static_cast<std::size_t>(source.normal_index) > normals.size() - mesh_normal_base
        || normals.size() - mesh_normal_base - static_cast<std::size_t>(source.normal_index) == 0) {
        error = GeometryAssemblyError::InvalidNormalIndex; return false;
    }
    const auto normal_index = mesh_normal_base + static_cast<std::size_t>(source.normal_index);
    const auto& vertex = vertices[static_cast<std::size_t>(source.vertex_index)];
    const auto& normal = normals[normal_index];
    output.position = vertex.position; output.normal = normal.direction;
    output.vertex_bone_index = vertex.bone_index; output.normal_bone_index = normal.bone_index;
    output.s = source.s; output.t = source.t; return true;
}
} // namespace
GeometryAssemblyResult assemble_studio_geometry_v10(
    std::span<const StudioMeshV10> meshes,
    std::span<const StudioVertexV10> vertices,
    std::span<const StudioNormalV10> normals,
    std::span<const TriangleCommandReadResult> command_streams) {
    GeometryAssemblyResult result{};
    if (meshes.size() != command_streams.size()) {
        result.error = GeometryAssemblyError::MeshCommandCountMismatch; return result;
    }
    std::uint64_t total_triangles = 0;
    for (std::size_t i=0; i<meshes.size(); ++i) {
        const auto& mesh=meshes[i]; const auto& commands=command_streams[i];
        if (mesh.num_triangles < 0 || mesh.num_normals < 0
            || static_cast<std::size_t>(mesh.num_normals) > normals.size() || !commands) {
            result.error=GeometryAssemblyError::InvalidMesh; return result;
        }
        if (commands.triangle_count != static_cast<std::uint64_t>(mesh.num_triangles)) {
            result.error=GeometryAssemblyError::TriangleCountMismatch; return result;
        }
        if (commands.triangle_count > std::numeric_limits<std::uint64_t>::max()-total_triangles) {
            result.error=GeometryAssemblyError::AllocationFailure; return result;
        }
        total_triangles += commands.triangle_count;
    }
    if (total_triangles > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())) {
        result.error=GeometryAssemblyError::AllocationFailure; return result;
    }
    try { result.triangles.reserve(static_cast<std::size_t>(total_triangles)); }
    catch (const std::bad_alloc&) { result.error=GeometryAssemblyError::AllocationFailure; return result; }

    for (std::size_t mesh_index=0; mesh_index<meshes.size(); ++mesh_index) {
        const auto& commands=command_streams[mesh_index];
        for (const auto& group : commands.groups) {
            if (group.type != TriangleGroupType::Strip && group.type != TriangleGroupType::Fan) {
                result.error=GeometryAssemblyError::InvalidGroupType; result.triangles.clear(); return result;
            }
            if (group.vertices.size()<3) {
                result.error=GeometryAssemblyError::TriangleCountMismatch; result.triangles.clear(); return result;
            }
            const auto emit_triangle = [&](const StudioTriangleVertexV10& a,
                const StudioTriangleVertexV10& b, const StudioTriangleVertexV10& c) -> bool {
                StudioTriangleV10 triangle{}; triangle.mesh_index=mesh_index;
                if (!make_render_vertex(a,vertices,normals,static_cast<std::size_t>(meshes[mesh_index].num_normals),
                    static_cast<std::size_t>(meshes[mesh_index].normal_index),triangle.vertices[0],result.error)
                    || !make_render_vertex(b,vertices,normals,static_cast<std::size_t>(meshes[mesh_index].num_normals),
                    static_cast<std::size_t>(meshes[mesh_index].normal_index),triangle.vertices[1],result.error)
                    || !make_render_vertex(c,vertices,normals,static_cast<std::size_t>(meshes[mesh_index].num_normals),
                    static_cast<std::size_t>(meshes[mesh_index].normal_index),triangle.vertices[2],result.error)) return false;
                try { result.triangles.push_back(triangle); }
                catch (const std::bad_alloc&) { result.error=GeometryAssemblyError::AllocationFailure; return false; }
                return true;
            };
            if (group.type==TriangleGroupType::Strip) {
                for (std::size_t i=2; i<group.vertices.size(); ++i) {
                    const auto& a=group.vertices[(i&1U)==0U ? i-2 : i-1];
                    const auto& b=group.vertices[(i&1U)==0U ? i-1 : i-2];
                    if (!emit_triangle(a,b,group.vertices[i])) { result.triangles.clear(); return result; }
                }
            } else {
                for (std::size_t i=2; i<group.vertices.size(); ++i) {
                    if (!emit_triangle(group.vertices[0],group.vertices[i-1],group.vertices[i])) {
                        result.triangles.clear(); return result;
                    }
                }
            }
        }
    }
    if (result.triangles.size()!=static_cast<std::size_t>(total_triangles)) {
        result.error=GeometryAssemblyError::TriangleCountMismatch; result.triangles.clear();
    }
    return result;
}
} // namespace sx::model
