#pragma once

#include "model/geometry_assembler.hpp"
#include "model/skin_family_reader.hpp"
#include "model/skin_family_selection.hpp"
#include "model/studio_body_part.hpp"
#include "model/studio_mesh.hpp"
#include "model/studio_sub_model.hpp"
#include "model/studio_header.hpp"
#include "model/studio_texture.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace sx::palette { class StudioTexturePaletteSession; }

namespace sx::model {

struct StudioModelBoundsV10 {
    StudioVector3V10 minimum{};
    StudioVector3V10 maximum{};
};

struct StudioModelFrameV10 {
    StudioVector3V10 target{};
    float radius{};
    float camera_distance{};
};

struct StudioRenderBatchV10 {
    std::size_t mesh_index{};
    std::size_t first_triangle{};
    std::size_t triangle_count{};
    std::optional<std::uint16_t> texture_slot{};
};

struct StudioRenderBatchViewV10 {
    std::size_t mesh_index{};
    std::span<const StudioTriangleV10> triangles{};
    const StudioTextureV10* texture{};
};

enum class StudioModelDocumentError : std::uint8_t {
    None = 0,
    HeaderReadFailed,
    SectionDirectoryFailed,
    TextureReadFailed,
    SkinFamilyReadFailed,
    BodyPartReadFailed,
    SubModelReadFailed,
    MeshReadFailed,
    VertexReadFailed,
    NormalReadFailed,
    TriangleCommandReadFailed,
    GeometryAssemblyFailed,
    AllocationFailure,
    PaletteBindingFailed
};

// Owns the original MDL bytes and decoded v10 data. Unknown sections remain
// preserved in source_file_bytes() for a future writer.
class StudioModelDocument {
public:
    StudioModelDocument();
    ~StudioModelDocument();
    StudioModelDocument(const StudioModelDocument&) = delete;
    StudioModelDocument& operator=(const StudioModelDocument&) = delete;
    StudioModelDocument(StudioModelDocument&&) = delete;
    StudioModelDocument& operator=(StudioModelDocument&&) = delete;

    [[nodiscard]] StudioModelDocumentError load(std::span<const std::byte> file_data);
    void close() noexcept;
    [[nodiscard]] bool is_loaded() const noexcept;
    [[nodiscard]] bool is_dirty() const noexcept;
    [[nodiscard]] const StudioHeaderV10* header() const noexcept;
    [[nodiscard]] const std::vector<StudioTextureV10>* textures() const noexcept;
    [[nodiscard]] const SkinFamilyReadResult* skin_families() const noexcept;
    [[nodiscard]] const std::vector<StudioBodyPartV10>* body_parts() const noexcept;
    [[nodiscard]] const std::vector<StudioSubModelV10>* sub_models() const noexcept;
    [[nodiscard]] const std::vector<StudioMeshV10>* meshes() const noexcept;
    [[nodiscard]] const std::vector<StudioTriangleV10>* triangles() const noexcept;
    [[nodiscard]] const std::vector<std::optional<std::uint16_t>>* mesh_texture_slots() const noexcept;
    [[nodiscard]] const std::vector<StudioRenderBatchV10>* render_batches() const noexcept;
    [[nodiscard]] std::optional<StudioRenderBatchViewV10> render_batch_view(
        std::size_t batch_index) const noexcept;
    [[nodiscard]] std::optional<StudioModelBoundsV10> bounds() const noexcept;
    [[nodiscard]] std::optional<StudioModelFrameV10> frame_parameters(
        float vertical_fov_degrees = 45.0f, float margin = 1.2f) const noexcept;
    [[nodiscard]] bool select_skin_family(std::size_t family_index) noexcept;
    [[nodiscard]] std::size_t selected_skin_family() const noexcept;
    [[nodiscard]] std::optional<std::uint16_t> texture_slot_for_skin_reference(
        std::size_t skin_reference) const noexcept;
    [[nodiscard]] std::optional<std::uint16_t> texture_slot_for_mesh(
        std::size_t mesh_index) const noexcept;
    [[nodiscard]] std::span<const std::byte> source_file_bytes() const noexcept;
    [[nodiscard]] sx::palette::StudioTexturePaletteSession* palette_session() noexcept;

private:
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace sx::model
