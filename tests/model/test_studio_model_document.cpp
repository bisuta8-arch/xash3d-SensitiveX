#include "model/studio_model_document.hpp"
#include "palette/studio_texture_palette_session.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace
{

void write_i32(std::vector<std::byte>& bytes, std::size_t offset, std::int32_t value)
{
    const auto raw = static_cast<std::uint32_t>(value);
    for (std::size_t i = 0; i < 4; ++i)
        bytes[offset + i] = static_cast<std::byte>((raw >> (i * 8)) & 0xffu);
}

std::vector<std::byte> make_one_texture_mdl()
{
    constexpr std::size_t header_size = 244;
    constexpr std::size_t texture_descriptor_size = 80;
    constexpr std::size_t pixel_offset = header_size + texture_descriptor_size;
    constexpr std::size_t file_size = pixel_offset + 1 + 768;

    std::vector<std::byte> bytes(file_size);
    bytes[0] = std::byte{'I'};
    bytes[1] = std::byte{'D'};
    bytes[2] = std::byte{'S'};
    bytes[3] = std::byte{'T'};
    write_i32(bytes, 4, 10);
    write_i32(bytes, 72, static_cast<std::int32_t>(file_size));

    // num_textures, texture_index and texture_data_index in the v10 header.
    write_i32(bytes, 180, 1);
    write_i32(bytes, 184, static_cast<std::int32_t>(header_size));
    write_i32(bytes, 188, static_cast<std::int32_t>(pixel_offset));

    bytes[header_size] = std::byte{'T'};
    write_i32(bytes, header_size + 64, 0); // flags
    write_i32(bytes, header_size + 68, 1); // width
    write_i32(bytes, header_size + 72, 1); // height
    write_i32(bytes, header_size + 76, static_cast<std::int32_t>(pixel_offset));
    bytes[pixel_offset] = std::byte{7};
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
    // All section counts and offsets remain zero.
    return bytes;
}

} // namespace

int main()
{
    sx::model::StudioModelDocument document;
    if (document.is_loaded() || document.is_dirty()
        || document.header() != nullptr || document.textures() != nullptr
        || document.palette_session() != nullptr)
        return 1;

    const auto mdl = make_one_texture_mdl();
    if (document.load(mdl) != sx::model::StudioModelDocumentError::None)
        return 2;

    if (!document.is_loaded() || document.is_dirty()
        || document.header() == nullptr || document.header()->num_textures != 1
        || document.textures() == nullptr || document.textures()->size() != 1
        || document.source_file_bytes().size() != mdl.size()
        || document.palette_session() == nullptr)
        return 3;

    if (!document.palette_session()->set_color(
            0, 5, sx::palette::PaletteColor{11, 22, 33}))
        return 4;
    if (!document.is_dirty())
        return 5;

    if (!document.palette_session()->reset_palette(0) || document.is_dirty())
        return 6;

    // A truncated header must not discard the already loaded document.
    const std::array<std::byte, 3> invalid{};
    if (document.load(invalid) != sx::model::StudioModelDocumentError::HeaderReadFailed
        || !document.is_loaded() || document.textures()->size() != 1)
        return 7;

    // A valid header with a malformed texture descriptor also preserves the old state.
    auto malformed = mdl;
    write_i32(malformed, 244 + 68, 0);
    if (document.load(malformed) != sx::model::StudioModelDocumentError::TextureReadFailed
        || !document.is_loaded() || document.textures()->size() != 1 || document.is_dirty())
        return 8;

    // A texture whose pixel data starts inside the header is rejected.
    auto bad_data_offset = mdl;
    write_i32(bad_data_offset, 244 + 76, 100);
    if (document.load(bad_data_offset) != sx::model::StudioModelDocumentError::TextureReadFailed
        || !document.is_loaded() || document.textures()->size() != 1)
        return 9;

    // A valid zero-texture model is accepted and replaces the previous document.
    const auto empty_mdl = make_zero_texture_mdl();
    if (document.load(empty_mdl) != sx::model::StudioModelDocumentError::None
        || !document.is_loaded() || document.is_dirty()
        || document.header()->num_textures != 0
        || document.textures()->empty()
        || document.source_file_bytes().size() != empty_mdl.size())
        return 10;

    // Loading another valid document replaces the empty document cleanly.
    if (document.load(mdl) != sx::model::StudioModelDocumentError::None
        || !document.is_loaded() || document.textures()->size() != 1
        || document.is_dirty())
        return 11;

    document.close();
    if (document.is_loaded() || document.is_dirty()
        || !document.source_file_bytes().empty())
        return 12;

    return 0;
}
