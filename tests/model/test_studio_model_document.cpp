#include "model/studio_model_document.hpp"
#include "palette/studio_texture_palette_session.hpp"

#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

namespace
{
void write_i16(std::vector<std::byte>& bytes, std::size_t offset, std::int16_t value)
{
    const auto raw = static_cast<std::uint16_t>(value);
    bytes[offset] = static_cast<std::byte>(raw & 0xffU);
    bytes[offset + 1] = static_cast<std::byte>((raw >> 8U) & 0xffU);
}

void write_i32(std::vector<std::byte>& bytes, std::size_t offset, std::int32_t value)
{
    const auto raw = static_cast<std::uint32_t>(value);
    for (std::size_t i = 0; i < 4; ++i)
        bytes[offset + i] = static_cast<std::byte>((raw >> (i * 8)) & 0xffu);
}

std::vector<std::byte> make_one_texture_mdl()
{
    constexpr std::size_t header_size = 244;
    constexpr std::size_t descriptor_size = 80;
    constexpr std::size_t pixel_offset = header_size + descriptor_size;
    constexpr std::size_t skin_offset = pixel_offset + 1 + 768;
    constexpr std::size_t file_size = skin_offset + 2;

    std::vector<std::byte> bytes(file_size);
    bytes[0] = std::byte{'I'};
    bytes[1] = std::byte{'D'};
    bytes[2] = std::byte{'S'};
    bytes[3] = std::byte{'T'};
    write_i32(bytes, 4, 10);
    write_i32(bytes, 72, static_cast<std::int32_t>(file_size));
    write_i32(bytes, 180, 1);
    write_i32(bytes, 184, static_cast<std::int32_t>(header_size));
    write_i32(bytes, 188, static_cast<std::int32_t>(pixel_offset));
    write_i32(bytes, 192, 1);
    write_i32(bytes, 196, 1);
    write_i32(bytes, 200, static_cast<std::int32_t>(skin_offset));

    bytes[header_size] = std::byte{'T'};
    write_i32(bytes, header_size + 64, 0);
    write_i32(bytes, header_size + 68, 1);
    write_i32(bytes, header_size + 72, 1);
    write_i32(bytes, header_size + 76, static_cast<std::int32_t>(pixel_offset));
    bytes[pixel_offset] = std::byte{7};
    write_i16(bytes, skin_offset, 0);
    return bytes;
}

std::vector<std::byte> make_one_mesh_mdl()
{
    constexpr std::size_t body_part_offset = 1097;
    constexpr std::size_t sub_model_offset = body_part_offset + 76;
    constexpr std::size_t mesh_offset = sub_model_offset + 112;
    constexpr std::size_t vertex_info_offset = mesh_offset + 20;
    constexpr std::size_t vertex_data_offset = vertex_info_offset + 3;
    constexpr std::size_t normal_info_offset = vertex_data_offset + 36;
    constexpr std::size_t normal_data_offset = normal_info_offset + 1;
    constexpr std::size_t command_offset = normal_data_offset + 12;
    constexpr std::size_t file_size = command_offset + 28;

    auto bytes = make_one_texture_mdl();
    bytes.resize(file_size);
    write_i32(bytes, 72, static_cast<std::int32_t>(file_size));
    write_i32(bytes, 140, 1); // one bone
    write_i32(bytes, 144, 244); // bone section offset required by the header
    write_i32(bytes, 204, 1);
    write_i32(bytes, 208, static_cast<std::int32_t>(body_part_offset));

    write_i32(bytes, body_part_offset + 64, 1);
    write_i32(bytes, body_part_offset + 68, 1);
    write_i32(bytes, body_part_offset + 72, static_cast<std::int32_t>(sub_model_offset));

    write_i32(bytes, sub_model_offset + 72, 1);
    write_i32(bytes, sub_model_offset + 76, static_cast<std::int32_t>(mesh_offset));
    write_i32(bytes, sub_model_offset + 80, 3);
    write_i32(bytes, sub_model_offset + 84, static_cast<std::int32_t>(vertex_info_offset));
    write_i32(bytes, sub_model_offset + 88, static_cast<std::int32_t>(vertex_data_offset));
    write_i32(bytes, sub_model_offset + 92, 1);
    write_i32(bytes, sub_model_offset + 96, static_cast<std::int32_t>(normal_info_offset));
    write_i32(bytes, sub_model_offset + 100, static_cast<std::int32_t>(normal_data_offset));

    write_i32(bytes, mesh_offset, 1);
    write_i32(bytes, mesh_offset + 4, static_cast<std::int32_t>(command_offset));
    write_i32(bytes, mesh_offset + 8, 0);
    write_i32(bytes, mesh_offset + 12, 1);
    write_i32(bytes, mesh_offset + 16, 0);

    const auto write_f32 = [&](std::size_t at, float value) {
        write_i32(bytes, at, static_cast<std::int32_t>(std::bit_cast<std::uint32_t>(value)));
    };
    for (std::size_t i = 0; i < 3; ++i) bytes[vertex_info_offset + i] = std::byte{0};
    write_f32(vertex_data_offset, 0.0f);
    write_f32(vertex_data_offset + 4, 0.0f);
    write_f32(vertex_data_offset + 8, 0.0f);
    write_f32(vertex_data_offset + 12, 1.0f);
    write_f32(vertex_data_offset + 16, 0.0f);
    write_f32(vertex_data_offset + 20, 0.0f);
    write_f32(vertex_data_offset + 24, 0.0f);
    write_f32(vertex_data_offset + 28, 1.0f);
    write_f32(vertex_data_offset + 32, 0.0f);
    bytes[normal_info_offset] = std::byte{0};
    write_f32(normal_data_offset, 0.0f);
    write_f32(normal_data_offset + 4, 0.0f);
    write_f32(normal_data_offset + 8, 1.0f);

    write_i16(bytes, command_offset, 3);
    for (std::int16_t i = 0; i < 3; ++i) {
        const auto at = command_offset + 2 + static_cast<std::size_t>(i) * 8;
        write_i16(bytes, at, i);
        write_i16(bytes, at + 2, 0);
        write_i16(bytes, at + 4, static_cast<std::int16_t>(i * 10));
        write_i16(bytes, at + 6, static_cast<std::int16_t>(i * 20));
    }
    write_i16(bytes, command_offset + 26, 0);
    return bytes;
}

std::vector<std::byte> make_zero_texture_mdl()
{
    constexpr std::size_t file_size = 244;
    std::vector<std::byte> bytes(file_size);
    bytes[0] = std::byte{'I'};
    bytes[1] = std::byte{'D'};
    bytes[2] = std::byte{'S'};
    bytes[3] = std::byte{'T'};
    write_i32(bytes, 4, 10);
    write_i32(bytes, 72, static_cast<std::int32_t>(file_size));
    return bytes;
}
}

int main()
{
    using E = sx::model::StudioModelDocumentError;
    sx::model::StudioModelDocument document;

    const auto fail = [](int n) {
        std::cerr << "FAILED studio_model_document step " << n << '\n';
        return n;
    };

    if (document.is_loaded() || document.is_dirty() || document.header() != nullptr
        || document.textures() != nullptr || document.skin_families() != nullptr
        || document.palette_session() != nullptr)
        return fail(1);

    const auto mdl = make_one_texture_mdl();
    const auto initial = document.load(mdl);
    if (initial != E::None)
    {
        std::cerr << "initial load error " << static_cast<int>(initial) << '\n';
        return fail(2);
    }

    if (!document.is_loaded() || document.is_dirty() || document.header() == nullptr
        || document.header()->num_textures != 1 || document.textures() == nullptr
        || document.textures()->size() != 1 || document.source_file_bytes().size() != mdl.size()
        || document.skin_families() == nullptr
        || document.skin_families()->family_count != 1
        || document.skin_families()->skin_reference_count != 1
        || document.skin_families()->family(0).size() != 1
        || document.skin_families()->family(0)[0] != 0
        || document.palette_session() == nullptr
        || document.selected_skin_family() != 0
        || document.texture_slot_for_skin_reference(0) != 0
        || document.texture_slot_for_skin_reference(1).has_value()
        || !document.select_skin_family(0)
        || document.select_skin_family(1)
        || document.is_dirty())
        return fail(3);

    const auto mesh_mdl = make_one_mesh_mdl();
    const auto mesh_load_result = document.load(mesh_mdl);
    if (mesh_load_result != E::None) {
        std::cerr << "mesh load error " << static_cast<int>(mesh_load_result) << '\n';
        return fail(40);
    }
    const auto model_bounds = document.bounds();
    if (!model_bounds || model_bounds->minimum.x != 0.0f
        || model_bounds->minimum.y != 0.0f || model_bounds->minimum.z != 0.0f
        || model_bounds->maximum.x != 1.0f || model_bounds->maximum.y != 1.0f
        || model_bounds->maximum.z != 0.0f)
        return fail(41);

    const auto frame = document.frame_parameters();
    if (!frame || std::abs(frame->target.x - 0.5f) > 0.0001f
        || std::abs(frame->target.y - 0.5f) > 0.0001f
        || std::abs(frame->target.z) > 0.0001f
        || std::abs(frame->radius - 0.70710678f) > 0.0001f
        || !std::isfinite(frame->camera_distance) || frame->camera_distance <= frame->radius
        || document.frame_parameters(0.0f).has_value()
        || document.frame_parameters(45.0f, 0.5f).has_value())
        return fail(42);

    if (document.body_parts() == nullptr || document.body_parts()->size() != 1
        || document.sub_models() == nullptr || document.sub_models()->size() != 1
        || document.meshes() == nullptr || document.meshes()->size() != 1
        || document.meshes()->front().skin_reference != 0
        || document.triangles() == nullptr || document.triangles()->size() != 1
        || document.triangles()->front().mesh_index != 0
        || document.triangles()->front().vertices[1].position.x != 1.0f
        || document.triangles()->front().vertices[2].position.y != 1.0f
        || document.triangles()->front().vertices[2].s != 20
        || document.triangles()->front().vertices[2].u != 20.0f
        || document.triangles()->front().vertices[2].v != 40.0f
        || document.mesh_texture_slots() == nullptr
        || document.mesh_texture_slots()->size() != 1
        || document.mesh_texture_slots()->front() != 0
        || document.render_batches() == nullptr
        || document.render_batches()->size() != 1
        || document.render_batches()->front().mesh_index != 0
        || document.render_batches()->front().first_triangle != 0
        || document.render_batches()->front().triangle_count != 1
        || document.render_batches()->front().texture_slot != 0
        || !document.render_batch_view(0).has_value()
        || document.render_batch_view(0)->mesh_index != 0
        || document.render_batch_view(0)->triangles.size() != 1
        || document.render_batch_view(0)->texture == nullptr
        || document.render_batch_view(0)->texture->width != 1
        || document.render_batch_view(0)->texture->height != 1
        || document.render_batch_view(1).has_value()
        || document.texture_slot_for_mesh(0) != 0
        || document.texture_slot_for_mesh(1).has_value()
        || !document.select_skin_family(0)
        || document.is_dirty())
        return fail(4);

    if (document.load(mdl) != E::None || document.meshes() == nullptr
        || !document.meshes()->empty() || document.triangles() == nullptr
        || !document.triangles()->empty() || document.palette_session() == nullptr)
        return fail(4);

    if (!document.palette_session()->set_color(
            0, 5, sx::palette::PaletteColor{11, 22, 33}))
        return fail(4);
    if (!document.is_dirty())
        return fail(5);
    if (!document.palette_session()->reset_palette(0) || document.is_dirty())
        return fail(6);

    const std::array<std::byte, 3> invalid{};
    if (document.load(invalid) != E::HeaderReadFailed
        || !document.is_loaded() || document.textures()->size() != 1)
        return fail(7);

    auto malformed_texture = mdl;
    write_i32(malformed_texture, 244 + 68, 0);
    if (document.load(malformed_texture) != E::TextureReadFailed
        || !document.is_loaded() || document.textures()->size() != 1 || document.is_dirty())
        return fail(8);

    auto bad_data_offset = mdl;
    write_i32(bad_data_offset, 244 + 76, 100);
    if (document.load(bad_data_offset) != E::TextureReadFailed
        || !document.is_loaded() || document.textures()->size() != 1)
        return fail(9);

    auto malformed_skin = mdl;
    write_i16(malformed_skin, malformed_skin.size() - 2, 1);
    if (document.load(malformed_skin) != E::SkinFamilyReadFailed
        || !document.is_loaded() || document.textures()->size() != 1
        || document.skin_families()->family(0)[0] != 0)
        return fail(10);

    const auto empty_mdl = make_zero_texture_mdl();
    const auto empty_result = document.load(empty_mdl);
    if (empty_result != E::None)
    {
        std::cerr << "empty load error " << static_cast<int>(empty_result) << '\n';
        return fail(11);
    }
    if (!document.is_loaded() || document.is_dirty() || document.header()->num_textures != 0
        || !document.textures()->empty() || document.bounds().has_value() || document.skin_families() == nullptr
        || !document.skin_families()->texture_indices.empty()
        || document.source_file_bytes().size() != empty_mdl.size())
        return fail(11);

    if (document.load(mdl) != E::None || !document.is_loaded()
        || document.textures()->size() != 1 || document.is_dirty())
        return fail(12);

    document.close();
    if (document.is_loaded() || document.is_dirty() || !document.source_file_bytes().empty()
        || document.skin_families() != nullptr)
        return fail(13);
    return 0;
}
