#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>

namespace sx::foundation
{

enum class ReadError : std::uint8_t
{
    None = 0,
    OutOfBounds
};

template <typename T>
struct ReadResult
{
    T value{};
    ReadError error{ReadError::None};

    [[nodiscard]] constexpr bool has_value() const noexcept
    {
        return error == ReadError::None;
    }

    [[nodiscard]] constexpr explicit operator bool() const noexcept
    {
        return has_value();
    }
};

// Reads fixed-width values from an immutable byte buffer.
// All multi-byte values are decoded as little-endian, independent of host byte order.
class ByteReader final
{
public:
    explicit ByteReader(std::span<const std::byte> data) noexcept;

    [[nodiscard]] std::size_t position() const noexcept;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] std::size_t remaining() const noexcept;
    [[nodiscard]] bool at_end() const noexcept;

    // A failed seek/skip leaves the current position unchanged.
    [[nodiscard]] bool seek(std::size_t absolute_position) noexcept;
    [[nodiscard]] bool skip(std::size_t byte_count) noexcept;

    [[nodiscard]] ReadResult<std::uint8_t> read_u8() noexcept;
    [[nodiscard]] ReadResult<std::int8_t> read_i8() noexcept;
    [[nodiscard]] ReadResult<std::uint16_t> read_u16_le() noexcept;
    [[nodiscard]] ReadResult<std::int16_t> read_i16_le() noexcept;
    [[nodiscard]] ReadResult<std::uint32_t> read_u32_le() noexcept;
    [[nodiscard]] ReadResult<std::int32_t> read_i32_le() noexcept;
    [[nodiscard]] ReadResult<float> read_f32_le() noexcept;
    [[nodiscard]] ReadResult<std::span<const std::byte>> read_bytes(std::size_t byte_count) noexcept;

private:
    [[nodiscard]] bool can_read(std::size_t byte_count) const noexcept;

    std::span<const std::byte> data_;
    std::size_t position_{0};
};

} // namespace sx::foundation
