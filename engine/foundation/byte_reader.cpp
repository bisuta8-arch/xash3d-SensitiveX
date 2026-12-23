#include "foundation/byte_reader.hpp"

#include <bit>

namespace sx::foundation
{

ByteReader::ByteReader(std::span<const std::byte> data) noexcept
    : data_(data)
{
}

std::size_t ByteReader::position() const noexcept
{
    return position_;
}

std::size_t ByteReader::size() const noexcept
{
    return data_.size();
}

std::size_t ByteReader::remaining() const noexcept
{
    return data_.size() - position_;
}

bool ByteReader::at_end() const noexcept
{
    return position_ == data_.size();
}

bool ByteReader::seek(std::size_t absolute_position) noexcept
{
    if (absolute_position > data_.size())
        return false;

    position_ = absolute_position;
    return true;
}

bool ByteReader::skip(std::size_t byte_count) noexcept
{
    if (!can_read(byte_count))
        return false;

    position_ += byte_count;
    return true;
}

ReadResult<std::uint8_t> ByteReader::read_u8() noexcept
{
    if (!can_read(1))
        return {{}, ReadError::OutOfBounds};

    const auto value = std::to_integer<std::uint8_t>(data_[position_]);
    ++position_;
    return {value, ReadError::None};
}

ReadResult<std::int8_t> ByteReader::read_i8() noexcept
{
    const auto result = read_u8();
    if (!result)
        return {{}, result.error};

    return {std::bit_cast<std::int8_t>(result.value), ReadError::None};
}

ReadResult<std::uint16_t> ByteReader::read_u16_le() noexcept
{
    if (!can_read(2))
        return {{}, ReadError::OutOfBounds};

    const auto b0 = std::to_integer<std::uint16_t>(data_[position_]);
    const auto b1 = std::to_integer<std::uint16_t>(data_[position_ + 1]);
    position_ += 2;

    return {static_cast<std::uint16_t>(b0 | (b1 << 8)), ReadError::None};
}

ReadResult<std::int16_t> ByteReader::read_i16_le() noexcept
{
    const auto result = read_u16_le();
    if (!result)
        return {{}, result.error};

    return {std::bit_cast<std::int16_t>(result.value), ReadError::None};
}

ReadResult<std::uint32_t> ByteReader::read_u32_le() noexcept
{
    if (!can_read(4))
        return {{}, ReadError::OutOfBounds};

    const auto b0 = std::to_integer<std::uint32_t>(data_[position_]);
    const auto b1 = std::to_integer<std::uint32_t>(data_[position_ + 1]);
    const auto b2 = std::to_integer<std::uint32_t>(data_[position_ + 2]);
    const auto b3 = std::to_integer<std::uint32_t>(data_[position_ + 3]);
    position_ += 4;

    return {
        b0 | (b1 << 8) | (b2 << 16) | (b3 << 24),
        ReadError::None
    };
}

ReadResult<std::int32_t> ByteReader::read_i32_le() noexcept
{
    const auto result = read_u32_le();
    if (!result)
        return {{}, result.error};

    return {std::bit_cast<std::int32_t>(result.value), ReadError::None};
}

ReadResult<float> ByteReader::read_f32_le() noexcept
{
    const auto result = read_u32_le();
    if (!result)
        return {{}, result.error};

    return {std::bit_cast<float>(result.value), ReadError::None};
}

ReadResult<std::span<const std::byte>> ByteReader::read_bytes(std::size_t byte_count) noexcept
{
    if (!can_read(byte_count))
        return {{}, ReadError::OutOfBounds};

    const auto result = data_.subspan(position_, byte_count);
    position_ += byte_count;
    return {result, ReadError::None};
}

bool ByteReader::can_read(std::size_t byte_count) const noexcept
{
    // remaining() is safe because position_ is always kept within data_.size().
    return byte_count <= remaining();
}

} // namespace sx::foundation
