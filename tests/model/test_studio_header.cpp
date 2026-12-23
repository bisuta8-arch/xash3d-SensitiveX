#include "model/studio_header.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace
{

using sx::model::HeaderReadError;
using sx::model::kStudioHeaderV10Size;
using sx::model::read_studio_header_v10;

using Buffer = std::array<std::byte, kStudioHeaderV10Size>;

void write_u32(Buffer& data, std::size_t offset, std::uint32_t value)
{
    for (std::size_t i = 0; i < 4; ++i)
        data[offset + i] = static_cast<std::byte>((value >> (i * 8)) & 0xFFU);
}

void write_i32(Buffer& data, std::size_t offset, std::int32_t value)
{
    write_u32(data, offset, static_cast<std::uint32_t>(value));
}

Buffer make_valid_header()
{
    Buffer data{};
    data[0] = std::byte{'I'};
    data[1] = std::byte{'D'};
    data[2] = std::byte{'S'};
    data[3] = std::byte{'T'};
    write_i32(data, 4, 10);
    data[8] = std::byte{'t'};
    data[9] = std::byte{'e'};
    data[10] = std::byte{'s'};
    data[11] = std::byte{'t'};
    write_i32(data, 72, static_cast<std::int32_t>(kStudioHeaderV10Size));
    return data;
}

bool test_valid_header()
{
    const auto data = make_valid_header();
    const auto result = read_studio_header_v10(data);

    return result
        && result.header.version == 10
        && result.header.length == static_cast<std::int32_t>(kStudioHeaderV10Size)
        && result.header.name[0] == 't'
        && result.header.name[3] == 't';
}

bool test_truncated_header()
{
    const auto data = make_valid_header();
    const auto result = read_studio_header_v10(
        std::span<const std::byte>{data.data(), data.size() - 1});

    return !result && result.error == HeaderReadError::TruncatedHeader;
}

bool test_invalid_identifier()
{
    auto data = make_valid_header();
    data[0] = std::byte{'X'};
    const auto result = read_studio_header_v10(data);

    return !result && result.error == HeaderReadError::InvalidIdentifier;
}

bool test_unsupported_version()
{
    auto data = make_valid_header();
    write_i32(data, 4, 9);
    const auto result = read_studio_header_v10(data);

    return !result && result.error == HeaderReadError::UnsupportedVersion;
}

bool test_invalid_declared_length()
{
    auto data = make_valid_header();
    write_i32(data, 72, static_cast<std::int32_t>(kStudioHeaderV10Size - 1));
    const auto result = read_studio_header_v10(data);

    return !result && result.error == HeaderReadError::InvalidDeclaredLength;
}

bool test_negative_count()
{
    auto data = make_valid_header();
    write_i32(data, 140, -1);
    const auto result = read_studio_header_v10(data);

    return !result && result.error == HeaderReadError::NegativeCount;
}

bool test_invalid_section_offset()
{
    auto data = make_valid_header();
    write_i32(data, 140, 1); // numbones
    write_i32(data, 144, 100); // boneindex points inside the header
    const auto result = read_studio_header_v10(data);

    return !result && result.error == HeaderReadError::InvalidSectionOffset;
}

bool test_negative_empty_section_offset()
{
    auto data = make_valid_header();
    write_i32(data, 144, -1); // Even an empty section must not have a negative offset.
    const auto result = read_studio_header_v10(data);

    return !result && result.error == HeaderReadError::InvalidSectionOffset;
}

bool test_declared_length_exceeds_buffer()
{
    auto data = make_valid_header();
    write_i32(data, 72, static_cast<std::int32_t>(kStudioHeaderV10Size + 1));
    const auto result = read_studio_header_v10(data);

    return !result && result.error == HeaderReadError::InvalidDeclaredLength;
}

} // namespace

int main()
{
    return test_valid_header()
        && test_truncated_header()
        && test_invalid_identifier()
        && test_unsupported_version()
        && test_invalid_declared_length()
        && test_negative_count()
        && test_invalid_section_offset()
        && test_negative_empty_section_offset()
        && test_declared_length_exceeds_buffer()
        ? 0 : 1;
}
