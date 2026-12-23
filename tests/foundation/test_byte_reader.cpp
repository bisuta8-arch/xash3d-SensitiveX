#include "foundation/byte_reader.hpp"

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>

using sx::foundation::ByteReader;
using sx::foundation::ReadError;

namespace
{

bool test_little_endian_primitives()
{
    constexpr std::array data{
        std::byte{0x7F},
        std::byte{0xFE}, std::byte{0xFF},
        std::byte{0xFE}, std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF},
        std::byte{0x00}, std::byte{0x00}, std::byte{0x80}, std::byte{0x3F}
    };

    ByteReader reader{data};

    const auto u8 = reader.read_u8();
    const auto i16 = reader.read_i16_le();
    const auto i32 = reader.read_i32_le();
    const auto f32 = reader.read_f32_le();

    return u8 && u8.value == 0x7F
        && i16 && i16.value == -2
        && i32 && i32.value == -2
        && f32 && f32.value == 1.0F
        && reader.at_end();
}

bool test_unsigned_reads()
{
    constexpr std::array data{
        std::byte{0x34}, std::byte{0x12},
        std::byte{0x78}, std::byte{0x56}, std::byte{0x34}, std::byte{0x12}
    };

    ByteReader reader{data};
    const auto u16 = reader.read_u16_le();
    const auto u32 = reader.read_u32_le();

    return u16 && u16.value == 0x1234
        && u32 && u32.value == 0x12345678;
}

bool test_bounds_and_position()
{
    constexpr std::array data{std::byte{0xAA}, std::byte{0xBB}};
    ByteReader reader{data};

    if (!reader.skip(1) || reader.position() != 1)
        return false;

    const auto failed = reader.read_u16_le();
    if (failed || failed.error != ReadError::OutOfBounds || reader.position() != 1)
        return false;

    if (reader.seek(3) || reader.position() != 1)
        return false;

    if (!reader.seek(2) || !reader.at_end())
        return false;

    const auto end_read = reader.read_u8();
    return !end_read && end_read.error == ReadError::OutOfBounds && reader.position() == 2;
}

bool test_byte_slices_and_zero_length()
{
    constexpr std::array data{
        std::byte{0x10}, std::byte{0x20}, std::byte{0x30}
    };
    ByteReader reader{data};

    const auto empty = reader.read_bytes(0);
    if (!empty || !empty.value.empty() || reader.position() != 0)
        return false;

    const auto bytes = reader.read_bytes(2);
    if (!bytes || bytes.value.size() != 2
        || bytes.value[0] != std::byte{0x10}
        || bytes.value[1] != std::byte{0x20})
        return false;

    const auto rest = reader.read_bytes(1);
    return rest && rest.value[0] == std::byte{0x30} && reader.at_end();
}

bool test_signed_byte()
{
    constexpr std::array data{std::byte{0xFF}};
    ByteReader reader{data};
    const auto value = reader.read_i8();

    return value && value.value == -1;
}

} // namespace

int main()
{
    return test_little_endian_primitives()
        && test_unsigned_reads()
        && test_bounds_and_position()
        && test_byte_slices_and_zero_length()
        && test_signed_byte()
        ? 0 : 1;
}
