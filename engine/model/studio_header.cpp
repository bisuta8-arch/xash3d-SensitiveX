#include "model/studio_header.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace sx::model
{
namespace
{

template <std::size_t N>
bool read_i32_fields(sx::foundation::ByteReader& reader, std::array<std::int32_t, N>& values) noexcept
{
    for (auto& value : values)
    {
        const auto result = reader.read_i32_le();
        if (!result)
            return false;
        value = result.value;
    }
    return true;
}

bool read_vec3(sx::foundation::ByteReader& reader, std::array<float, 3>& values) noexcept
{
    for (auto& value : values)
    {
        const auto result = reader.read_f32_le();
        if (!result)
            return false;
        value = result.value;
    }
    return true;
}

bool valid_count_offset(std::int32_t count, std::int32_t offset, std::int32_t file_length) noexcept
{
    if (count < 0 || offset < 0)
        return false;

    if (count == 0)
        return true;

    return offset >= static_cast<std::int32_t>(kStudioHeaderV10Size)
        && offset < file_length;
}

bool has_nonnegative_counts(const StudioHeaderV10& h) noexcept
{
    return h.num_bones >= 0
        && h.num_bone_controllers >= 0
        && h.num_hitboxes >= 0
        && h.num_sequences >= 0
        && h.num_sequence_groups >= 0
        && h.num_textures >= 0
        && h.num_skin_refs >= 0
        && h.num_skin_families >= 0
        && h.num_body_parts >= 0
        && h.num_attachments >= 0
        && h.num_transitions >= 0;
}

bool valid_section_offsets(const StudioHeaderV10& h) noexcept
{
    return valid_count_offset(h.num_bones, h.bone_index, h.length)
        && valid_count_offset(h.num_bone_controllers, h.bone_controller_index, h.length)
        && valid_count_offset(h.num_hitboxes, h.hitbox_index, h.length)
        && valid_count_offset(h.num_sequences, h.sequence_index, h.length)
        && valid_count_offset(h.num_sequence_groups, h.sequence_group_index, h.length)
        && valid_count_offset(h.num_textures, h.texture_index, h.length)
        && valid_count_offset(h.num_skin_families, h.skin_index, h.length)
        && valid_count_offset(h.num_body_parts, h.body_part_index, h.length)
        && valid_count_offset(h.num_attachments, h.attachment_index, h.length)
        && valid_count_offset(h.num_transitions, h.transition_index, h.length);
}

} // namespace

HeaderReadResult read_studio_header_v10(std::span<const std::byte> file_data) noexcept
{
    HeaderReadResult result{};

    if (file_data.size() < kStudioHeaderV10Size)
    {
        result.error = HeaderReadError::TruncatedHeader;
        return result;
    }

    sx::foundation::ByteReader reader{file_data};

    const auto identifier = reader.read_bytes(4);
    if (!identifier)
    {
        result.error = HeaderReadError::TruncatedHeader;
        return result;
    }

    constexpr std::array<char, 4> expected_ident{'I', 'D', 'S', 'T'};
    for (std::size_t i = 0; i < expected_ident.size(); ++i)
    {
        const auto byte = std::to_integer<unsigned char>(identifier.value[i]);
        result.header.ident[i] = static_cast<char>(byte);
    }

    if (result.header.ident != expected_ident)
    {
        result.error = HeaderReadError::InvalidIdentifier;
        return result;
    }

    const auto version = reader.read_i32_le();
    if (!version)
    {
        result.error = HeaderReadError::TruncatedHeader;
        return result;
    }
    result.header.version = version.value;

    if (result.header.version != kStudioVersion)
    {
        result.error = HeaderReadError::UnsupportedVersion;
        return result;
    }

    const auto name = reader.read_bytes(result.header.name.size());
    if (!name)
    {
        result.error = HeaderReadError::TruncatedHeader;
        return result;
    }
    for (std::size_t i = 0; i < result.header.name.size(); ++i)
        result.header.name[i] = static_cast<char>(std::to_integer<unsigned char>(name.value[i]));

    const auto length = reader.read_i32_le();
    if (!length)
    {
        result.error = HeaderReadError::TruncatedHeader;
        return result;
    }
    result.header.length = length.value;

    if (result.header.length < static_cast<std::int32_t>(kStudioHeaderV10Size)
        || static_cast<std::size_t>(result.header.length) > file_data.size())
    {
        result.error = HeaderReadError::InvalidDeclaredLength;
        return result;
    }

    if (!read_vec3(reader, result.header.eye_position)
        || !read_vec3(reader, result.header.min)
        || !read_vec3(reader, result.header.max)
        || !read_vec3(reader, result.header.bbmin)
        || !read_vec3(reader, result.header.bbmax))
    {
        result.error = HeaderReadError::TruncatedHeader;
        return result;
    }

    std::array<std::int32_t, 27> fields{};
    if (!read_i32_fields(reader, fields))
    {
        result.error = HeaderReadError::TruncatedHeader;
        return result;
    }

    auto& h = result.header;
    h.flags = fields[0];
    h.num_bones = fields[1];
    h.bone_index = fields[2];
    h.num_bone_controllers = fields[3];
    h.bone_controller_index = fields[4];
    h.num_hitboxes = fields[5];
    h.hitbox_index = fields[6];
    h.num_sequences = fields[7];
    h.sequence_index = fields[8];
    h.num_sequence_groups = fields[9];
    h.sequence_group_index = fields[10];
    h.num_textures = fields[11];
    h.texture_index = fields[12];
    h.texture_data_index = fields[13];
    h.num_skin_refs = fields[14];
    h.num_skin_families = fields[15];
    h.skin_index = fields[16];
    h.num_body_parts = fields[17];
    h.body_part_index = fields[18];
    h.num_attachments = fields[19];
    h.attachment_index = fields[20];
    h.studio_header2_index = fields[21];
    h.unused = fields[22];
    h.unused2 = fields[23];
    h.unused3 = fields[24];
    h.num_transitions = fields[25];
    h.transition_index = fields[26];

    if (!has_nonnegative_counts(h))
    {
        result.error = HeaderReadError::NegativeCount;
        return result;
    }

    if (!valid_section_offsets(h))
    {
        result.error = HeaderReadError::InvalidSectionOffset;
        return result;
    }

    if (h.texture_data_index < 0
        || (h.texture_data_index != 0
            && h.texture_data_index >= h.length))
    {
        result.error = HeaderReadError::InvalidSectionOffset;
        return result;
    }

    if (h.studio_header2_index < 0
        || (h.studio_header2_index != 0
            && h.studio_header2_index >= h.length))
    {
        result.error = HeaderReadError::InvalidSectionOffset;
        return result;
    }

    return result;
}

} // namespace sx::model
