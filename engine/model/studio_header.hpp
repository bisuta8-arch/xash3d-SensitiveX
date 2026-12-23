#pragma once

#include "foundation/byte_reader.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace sx::model
{

inline constexpr std::size_t kStudioHeaderV10Size = 244;
inline constexpr std::int32_t kStudioVersion = 10;

struct StudioHeaderV10
{
    std::array<char, 4> ident{};
    std::int32_t version{};
    std::array<char, 64> name{};
    std::int32_t length{};

    std::array<float, 3> eye_position{};
    std::array<float, 3> min{};
    std::array<float, 3> max{};
    std::array<float, 3> bbmin{};
    std::array<float, 3> bbmax{};

    std::int32_t flags{};
    std::int32_t num_bones{};
    std::int32_t bone_index{};
    std::int32_t num_bone_controllers{};
    std::int32_t bone_controller_index{};
    std::int32_t num_hitboxes{};
    std::int32_t hitbox_index{};
    std::int32_t num_sequences{};
    std::int32_t sequence_index{};
    std::int32_t num_sequence_groups{};
    std::int32_t sequence_group_index{};
    std::int32_t num_textures{};
    std::int32_t texture_index{};
    std::int32_t texture_data_index{};
    std::int32_t num_skin_refs{};
    std::int32_t num_skin_families{};
    std::int32_t skin_index{};
    std::int32_t num_body_parts{};
    std::int32_t body_part_index{};
    std::int32_t num_attachments{};
    std::int32_t attachment_index{};
    std::int32_t studio_header2_index{};
    std::int32_t unused{};
    std::int32_t unused2{};
    std::int32_t unused3{};
    std::int32_t num_transitions{};
    std::int32_t transition_index{};
};

enum class HeaderReadError : std::uint8_t
{
    None = 0,
    TruncatedHeader,
    InvalidIdentifier,
    UnsupportedVersion,
    InvalidDeclaredLength,
    NegativeCount,
    InvalidSectionOffset
};

struct HeaderReadResult
{
    StudioHeaderV10 header{};
    HeaderReadError error{HeaderReadError::None};

    [[nodiscard]] constexpr bool has_value() const noexcept
    {
        return error == HeaderReadError::None;
    }

    [[nodiscard]] constexpr explicit operator bool() const noexcept
    {
        return has_value();
    }
};

// Decodes the classic GoldSrc IDST studio header (version 10).
// Does not decode section records or allocate memory based on file values.
[[nodiscard]] HeaderReadResult read_studio_header_v10(
    std::span<const std::byte> file_data) noexcept;

} // namespace sx::model
