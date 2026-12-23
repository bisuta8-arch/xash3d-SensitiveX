#include "model/studio_model_document.hpp"
#include "palette/studio_texture_palette_session.hpp"

#include <array>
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
    constexpr std::size_t file_size = mesh_offset + 20;

    auto bytes = make_one_texture_mdl();
    bytes.resize(file_size);
    write_i32(bytes, 72, static_cast<std::int32_t>(file_size));
    write_i32(bytes, 204, 1);
    write_i32(bytes, 208, static_cast<std::int32_t>(body_part_offset));

    write_i32(bytes, body_part_offset + 64, 1);
    write_i32(bytes, body_part_offset + 68, 1);
    write_i32(bytes, body_part_offset + 72, static_cast<std::int32_t>(sub_model_offset));

    write_i32(bytes, sub_model_offset + 72, 1);
    write_i32(bytes, sub_model_offset + 76, static_cast<std::int32_t>(mesh_offset));

    write_i32(bytes, mesh_offset, 0);
    write_i32(bytes, mesh_offset + 4, 0);
    write_i32(bytes, mesh_offset + 8, 0);
    write_i32(bytes, mesh_offset + 12, 0);
    write_i32(bytes, mesh_offset + 16, 0);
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
    if (document.load(mesh_mdl) != E::None
        || document.body_parts() == nullptr || document.body_parts()->size() != 1
        || document.sub_models() == nullptr || document.sub_models()->size() != 1
        || document.meshes() == nullptr || document.meshes()->size() != 1
        || document.meshes()->front().skin_reference != 0
        || document.texture_slot_for_mesh(0) != 0
        || document.texture_slot_for_mesh(1).has_value()
        || !document.select_skin_family(0)
        || document.is_dirty())
        return fail(4);

    if (document.load(mdl) != E::None || document.meshes() == nullptr
        || !document.meshes()->empty() || document.palette_session() == nullptr)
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
        || !document.textures()->empty() || document.skin_families() == nullptr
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
