#pragma once
#include "model/studio_geometry.hpp"
#include "model/studio_mesh.hpp"
#include "model/triangle_command_reader.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
namespace sx::model {
struct StudioRenderVertexV10 {
    StudioVector3V10 position{};
    StudioVector3V10 normal{};
    std::uint8_t vertex_bone_index{};
    std::uint8_t normal_bone_index{};
    std::int16_t s{};
    std::int16_t t{};
    float u{};
    float v{};
};
struct StudioTriangleV10 {
    std::array<StudioRenderVertexV10, 3> vertices{};
    std::size_t mesh_index{};
};
enum class GeometryAssemblyError : std::uint8_t {
    None = 0, InvalidMesh, MeshCommandCountMismatch, TriangleCountMismatch,
    InvalidGroupType, InvalidVertexIndex, InvalidNormalIndex, AllocationFailure
};
struct GeometryAssemblyResult {
    std::vector<StudioTriangleV10> triangles{};
    GeometryAssemblyError error{GeometryAssemblyError::None};
    [[nodiscard]] bool has_value() const noexcept { return error == GeometryAssemblyError::None; }
    [[nodiscard]] explicit operator bool() const noexcept { return has_value(); }
};
// Assembles one SubModel's decoded arrays and one parsed command result per mesh.
[[nodiscard]] GeometryAssemblyResult assemble_studio_geometry_v10(
    std::span<const StudioMeshV10> meshes,
    std::span<const StudioVertexV10> vertices,
    std::span<const StudioNormalV10> normals,
    std::span<const TriangleCommandReadResult> command_streams);
} // namespace sx::model
