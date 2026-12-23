#include "model/studio_model_document.hpp"

#include "model/body_part_reader.hpp"
#include "model/geometry_assembler.hpp"
#include "model/mesh_reader.hpp"
#include "model/normal_reader.hpp"
#include "model/section_directory.hpp"
#include "model/sub_model_reader.hpp"
#include "model/texture_reader.hpp"
#include "model/triangle_command_reader.hpp"
#include "model/vertex_reader.hpp"
#include "palette/studio_texture_palette_session.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <new>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace sx::model {

struct StudioModelDocument::State {
    std::vector<std::byte> source_bytes;
    StudioHeaderV10 header{};
    std::vector<StudioTextureV10> textures;
    SkinFamilyReadResult skin_families;
    std::vector<StudioBodyPartV10> body_parts;
    std::vector<StudioSubModelV10> sub_models;
    std::vector<StudioMeshV10> meshes;
    std::vector<StudioTriangleV10> triangles;
    std::vector<std::optional<std::uint16_t>> mesh_texture_slots;
    std::vector<StudioRenderBatchV10> render_batches;
    SkinFamilySelection skin_family_selection;
    sx::palette::StudioTexturePaletteSession palette_session;
};

namespace {
template <typename StateT>
void update_normalized_uvs(StateT& state) noexcept {
    for (auto& triangle : state.triangles) {
        if (triangle.mesh_index >= state.mesh_texture_slots.size()) continue;
        const auto slot = state.mesh_texture_slots[triangle.mesh_index];
        if (!slot || *slot >= state.textures.size()) {
            for (auto& vertex : triangle.vertices) { vertex.u = 0.0f; vertex.v = 0.0f; }
            continue;
        }
        const auto& texture = state.textures[*slot];
        if (texture.width <= 0 || texture.height <= 0) {
            for (auto& vertex : triangle.vertices) { vertex.u = 0.0f; vertex.v = 0.0f; }
            continue;
        }
        for (auto& vertex : triangle.vertices) {
            vertex.u = static_cast<float>(vertex.s) / static_cast<float>(texture.width);
            vertex.v = static_cast<float>(vertex.t) / static_cast<float>(texture.height);
        }
    }
}
} // namespace

StudioModelDocument::StudioModelDocument() = default;
StudioModelDocument::~StudioModelDocument() = default;

StudioModelDocumentError StudioModelDocument::load(std::span<const std::byte> file_data) {
    try {
        auto next = std::make_unique<State>();
        next->source_bytes.assign(file_data.begin(), file_data.end());

        const auto header_result = read_studio_header_v10(next->source_bytes);
        if (!header_result) return StudioModelDocumentError::HeaderReadFailed;
        next->header = header_result.header;

        const auto directory = build_section_directory(next->header);
        if (!directory) return StudioModelDocumentError::SectionDirectoryFailed;

        const auto body_part_result = read_studio_body_parts_v10(
            next->source_bytes, next->header, directory);
        if (!body_part_result)
            return body_part_result.error == BodyPartReadError::AllocationFailure
                ? StudioModelDocumentError::AllocationFailure
                : StudioModelDocumentError::BodyPartReadFailed;
        next->body_parts = std::move(body_part_result.body_parts);

        const auto sub_model_result = read_studio_sub_models_v10(
            next->source_bytes, next->header.length, next->body_parts);
        if (!sub_model_result)
            return sub_model_result.error == SubModelReadError::AllocationFailure
                ? StudioModelDocumentError::AllocationFailure
                : StudioModelDocumentError::SubModelReadFailed;
        next->sub_models = std::move(sub_model_result.sub_models);

        const auto mesh_result = read_studio_meshes_v10(
            next->source_bytes, next->header.length, next->header.num_skin_refs,
            next->sub_models);
        if (!mesh_result)
            return mesh_result.error == MeshReadError::AllocationFailure
                ? StudioModelDocumentError::AllocationFailure
                : StudioModelDocumentError::MeshReadFailed;
        next->meshes = std::move(mesh_result.meshes);

        // Mesh records are flattened in the same submodel order as this cursor.
        std::size_t mesh_base = 0;
        for (const auto& sub_model : next->sub_models) {
            const auto mesh_count = static_cast<std::size_t>(sub_model.num_meshes);
            if (mesh_count > next->meshes.size() - mesh_base)
                return StudioModelDocumentError::MeshReadFailed;

            const auto vertices = read_studio_vertices_v10(
                next->source_bytes, next->header.length, next->header.num_bones, sub_model);
            if (!vertices)
                return vertices.error == GeometryReadError::AllocationFailure
                    ? StudioModelDocumentError::AllocationFailure
                    : StudioModelDocumentError::VertexReadFailed;

            const auto normals = read_studio_normals_v10(
                next->source_bytes, next->header.length, next->header.num_bones, sub_model);
            if (!normals)
                return normals.error == GeometryReadError::AllocationFailure
                    ? StudioModelDocumentError::AllocationFailure
                    : StudioModelDocumentError::NormalReadFailed;

            const auto sub_meshes = std::span<const StudioMeshV10>{next->meshes}.subspan(
                mesh_base, mesh_count);
            std::vector<TriangleCommandReadResult> command_streams;
            command_streams.reserve(mesh_count);
            for (const auto& mesh : sub_meshes) {
                auto commands = read_studio_triangle_commands_v10(
                    next->source_bytes, next->header.length, mesh.triangle_index,
                    mesh.num_triangles, sub_model.num_vertices, sub_model.num_normals);
                if (!commands)
                    return commands.error == TriangleCommandReadError::AllocationFailure
                        ? StudioModelDocumentError::AllocationFailure
                        : StudioModelDocumentError::TriangleCommandReadFailed;
                command_streams.push_back(std::move(commands));
            }

            auto assembled = assemble_studio_geometry_v10(
                sub_meshes, vertices.vertices, normals.normals, command_streams);
            if (!assembled)
                return assembled.error == GeometryAssemblyError::AllocationFailure
                    ? StudioModelDocumentError::AllocationFailure
                    : StudioModelDocumentError::GeometryAssemblyFailed;

            for (auto& triangle : assembled.triangles)
                triangle.mesh_index += mesh_base;
            next->triangles.insert(next->triangles.end(),
                assembled.triangles.begin(), assembled.triangles.end());
            mesh_base += mesh_count;
        }

        auto skin_result = read_studio_skin_families_v10(next->source_bytes, next->header);
        if (!skin_result)
            return skin_result.error == SkinFamilyReadError::AllocationFailure
                ? StudioModelDocumentError::AllocationFailure
                : StudioModelDocumentError::SkinFamilyReadFailed;
        next->skin_families = std::move(skin_result);

        next->mesh_texture_slots.reserve(next->meshes.size());
        next->render_batches.reserve(next->meshes.size());
        std::size_t triangle_cursor = 0;
        for (std::size_t mesh_index = 0; mesh_index < next->meshes.size(); ++mesh_index) {
            const auto slot = next->skin_family_selection.texture_slot(
                next->skin_families,
                static_cast<std::size_t>(next->meshes[mesh_index].skin_reference));
            next->mesh_texture_slots.push_back(slot);

            StudioRenderBatchV10 batch{};
            batch.mesh_index = mesh_index;
            batch.first_triangle = triangle_cursor;
            batch.texture_slot = slot;
            while (triangle_cursor < next->triangles.size()
                && next->triangles[triangle_cursor].mesh_index == mesh_index) {
                ++batch.triangle_count;
                ++triangle_cursor;
            }
            next->render_batches.push_back(batch);
        }
        if (triangle_cursor != next->triangles.size())
            return StudioModelDocumentError::GeometryAssemblyFailed;

        auto texture_result = read_studio_textures_v10(
            next->source_bytes, next->header.length, next->header, directory);
        if (!texture_result) return StudioModelDocumentError::TextureReadFailed;
        next->textures = std::move(texture_result.textures);
        update_normalized_uvs(*next);
        if (!next->palette_session.bind(next->textures))
            return StudioModelDocumentError::PaletteBindingFailed;

        state_ = std::move(next);
        return StudioModelDocumentError::None;
    } catch (const std::bad_alloc&) {
        return StudioModelDocumentError::AllocationFailure;
    } catch (const std::length_error&) {
        return StudioModelDocumentError::AllocationFailure;
    }
}

void StudioModelDocument::close() noexcept { state_.reset(); }
bool StudioModelDocument::is_loaded() const noexcept { return state_ != nullptr; }

bool StudioModelDocument::is_dirty() const noexcept {
    if (!state_) return false;
    for (std::size_t i = 0; i < state_->textures.size(); ++i)
        if (state_->palette_session.is_modified(i)) return true;
    return false;
}

const StudioHeaderV10* StudioModelDocument::header() const noexcept {
    return state_ ? &state_->header : nullptr;
}
const std::vector<StudioTextureV10>* StudioModelDocument::textures() const noexcept {
    return state_ ? &state_->textures : nullptr;
}
const SkinFamilyReadResult* StudioModelDocument::skin_families() const noexcept {
    return state_ ? &state_->skin_families : nullptr;
}
const std::vector<StudioBodyPartV10>* StudioModelDocument::body_parts() const noexcept {
    return state_ ? &state_->body_parts : nullptr;
}
const std::vector<StudioSubModelV10>* StudioModelDocument::sub_models() const noexcept {
    return state_ ? &state_->sub_models : nullptr;
}
const std::vector<StudioMeshV10>* StudioModelDocument::meshes() const noexcept {
    return state_ ? &state_->meshes : nullptr;
}
const std::vector<StudioTriangleV10>* StudioModelDocument::triangles() const noexcept {
    return state_ ? &state_->triangles : nullptr;
}
const std::vector<std::optional<std::uint16_t>>*
StudioModelDocument::mesh_texture_slots() const noexcept {
    return state_ ? &state_->mesh_texture_slots : nullptr;
}
const std::vector<StudioRenderBatchV10>*
StudioModelDocument::render_batches() const noexcept {
    return state_ ? &state_->render_batches : nullptr;
}

std::optional<StudioRenderBatchViewV10>
StudioModelDocument::render_batch_view(std::size_t batch_index) const noexcept {
    if (!state_ || batch_index >= state_->render_batches.size()) return std::nullopt;
    const auto& batch = state_->render_batches[batch_index];
    if (batch.first_triangle > state_->triangles.size()
        || batch.triangle_count > state_->triangles.size() - batch.first_triangle)
        return std::nullopt;

    StudioRenderBatchViewV10 view{};
    view.mesh_index = batch.mesh_index;
    view.triangles = std::span<const StudioTriangleV10>{state_->triangles}.subspan(
        batch.first_triangle, batch.triangle_count);
    if (batch.texture_slot && *batch.texture_slot < state_->textures.size())
        view.texture = &state_->textures[*batch.texture_slot];
    return view;
}

std::optional<StudioModelBoundsV10> StudioModelDocument::bounds() const noexcept {
    if (!state_) return std::nullopt;

    StudioModelBoundsV10 result{};
    bool has_vertex = false;
    const auto include = [&](const StudioVector3V10& position) {
        if (!std::isfinite(position.x) || !std::isfinite(position.y)
            || !std::isfinite(position.z))
            return;
        if (!has_vertex) {
            result.minimum = position;
            result.maximum = position;
            has_vertex = true;
            return;
        }
        result.minimum.x = std::min(result.minimum.x, position.x);
        result.minimum.y = std::min(result.minimum.y, position.y);
        result.minimum.z = std::min(result.minimum.z, position.z);
        result.maximum.x = std::max(result.maximum.x, position.x);
        result.maximum.y = std::max(result.maximum.y, position.y);
        result.maximum.z = std::max(result.maximum.z, position.z);
    };

    for (const auto& triangle : state_->triangles)
        for (const auto& vertex : triangle.vertices)
            include(vertex.position);

    return has_vertex ? std::optional<StudioModelBoundsV10>{result} : std::nullopt;
}

std::optional<StudioModelFrameV10> StudioModelDocument::frame_parameters(
    float vertical_fov_degrees, float margin) const noexcept {
    if (!std::isfinite(vertical_fov_degrees) || vertical_fov_degrees <= 0.0f
        || vertical_fov_degrees >= 179.0f || !std::isfinite(margin) || margin < 1.0f)
        return std::nullopt;

    const auto model_bounds = bounds();
    if (!model_bounds) return std::nullopt;

    StudioModelFrameV10 frame{};
    frame.target.x = (model_bounds->minimum.x + model_bounds->maximum.x) * 0.5f;
    frame.target.y = (model_bounds->minimum.y + model_bounds->maximum.y) * 0.5f;
    frame.target.z = (model_bounds->minimum.z + model_bounds->maximum.z) * 0.5f;

    const float dx = model_bounds->maximum.x - model_bounds->minimum.x;
    const float dy = model_bounds->maximum.y - model_bounds->minimum.y;
    const float dz = model_bounds->maximum.z - model_bounds->minimum.z;
    frame.radius = 0.5f * std::sqrt(dx * dx + dy * dy + dz * dz);
    const float half_fov_radians = vertical_fov_degrees
        * 0.008726646259971648f;
    const float sine = std::sin(half_fov_radians);
    if (!std::isfinite(frame.radius) || !std::isfinite(sine) || sine <= 0.0f)
        return std::nullopt;
    frame.camera_distance = (frame.radius > 0.0f ? frame.radius : 1.0f)
        * margin / sine;
    if (!std::isfinite(frame.camera_distance)) return std::nullopt;
    return frame;
}

bool StudioModelDocument::select_skin_family(std::size_t family_index) noexcept {
    if (!state_ || !state_->skin_family_selection.select(state_->skin_families, family_index))
        return false;
    for (std::size_t i = 0; i < state_->meshes.size(); ++i) {
        const auto slot = state_->skin_family_selection.texture_slot(
            state_->skin_families,
            static_cast<std::size_t>(state_->meshes[i].skin_reference));
        state_->mesh_texture_slots[i] = slot;
        state_->render_batches[i].texture_slot = slot;
    }
    update_normalized_uvs(*state_);
    return true;
}
std::size_t StudioModelDocument::selected_skin_family() const noexcept {
    return state_ ? state_->skin_family_selection.selected_family() : 0;
}
std::optional<std::uint16_t> StudioModelDocument::texture_slot_for_skin_reference(
    std::size_t skin_reference) const noexcept {
    if (!state_) return std::nullopt;
    return state_->skin_family_selection.texture_slot(state_->skin_families, skin_reference);
}
std::optional<std::uint16_t> StudioModelDocument::texture_slot_for_mesh(
    std::size_t mesh_index) const noexcept {
    if (!state_ || mesh_index >= state_->meshes.size()) return std::nullopt;
    return state_->skin_family_selection.texture_slot(
        state_->skin_families,
        static_cast<std::size_t>(state_->meshes[mesh_index].skin_reference));
}
std::span<const std::byte> StudioModelDocument::source_file_bytes() const noexcept {
    return state_ ? std::span<const std::byte>{state_->source_bytes}
                  : std::span<const std::byte>{};
}
sx::palette::StudioTexturePaletteSession* StudioModelDocument::palette_session() noexcept {
    return state_ ? &state_->palette_session : nullptr;
}

} // namespace sx::model
