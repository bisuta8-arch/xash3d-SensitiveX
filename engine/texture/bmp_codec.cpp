#include "texture/bmp_codec.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <stdexcept>

namespace sx::texture {
namespace {

[[nodiscard]] std::uint16_t read_u16(
    std::span<const std::uint8_t> data, std::size_t offset) noexcept {
    return static_cast<std::uint16_t>(data[offset])
        | static_cast<std::uint16_t>(static_cast<std::uint16_t>(data[offset + 1U]) << 8U);
}

[[nodiscard]] std::uint32_t read_u32(
    std::span<const std::uint8_t> data, std::size_t offset) noexcept {
    return static_cast<std::uint32_t>(data[offset])
        | (static_cast<std::uint32_t>(data[offset + 1U]) << 8U)
        | (static_cast<std::uint32_t>(data[offset + 2U]) << 16U)
        | (static_cast<std::uint32_t>(data[offset + 3U]) << 24U);
}

void write_u16(std::vector<std::uint8_t>& out, std::size_t offset,
    std::uint16_t value) noexcept {
    out[offset] = static_cast<std::uint8_t>(value & 0xffU);
    out[offset + 1U] = static_cast<std::uint8_t>((value >> 8U) & 0xffU);
}

void write_u32(std::vector<std::uint8_t>& out, std::size_t offset,
    std::uint32_t value) noexcept {
    for (unsigned i = 0; i < 4U; ++i)
        out[offset + i] = static_cast<std::uint8_t>((value >> (i * 8U)) & 0xffU);
}

[[nodiscard]] bool checked_image_size(std::uint32_t width, std::uint32_t height,
    std::size_t bytes_per_pixel, std::size_t& output) noexcept {
    if (width == 0U || height == 0U) return false;
    const auto w = static_cast<std::size_t>(width);
    const auto h = static_cast<std::size_t>(height);
    if (w > std::numeric_limits<std::size_t>::max() / bytes_per_pixel) return false;
    const auto row = w * bytes_per_pixel;
    if (h > std::numeric_limits<std::size_t>::max() / row) return false;
    output = row * h;
    return true;
}

} // namespace

ImageIoResult decode_bmp(std::span<const std::uint8_t> bytes) {
    ImageIoResult result{};
    if (bytes.size() < 54U || bytes[0] != 'B' || bytes[1] != 'M') {
        result.error = ImageIoError::InvalidHeader;
        return result;
    }

    const auto pixel_offset = static_cast<std::size_t>(read_u32(bytes, 10U));
    const auto dib_size = read_u32(bytes, 14U);
    if (dib_size < 40U || static_cast<std::uint64_t>(14U) + dib_size > bytes.size()
        || pixel_offset < static_cast<std::size_t>(14U + dib_size)) {
        result.error = ImageIoError::InvalidHeader;
        return result;
    }

    const auto raw_width = static_cast<std::int32_t>(read_u32(bytes, 18U));
    const auto raw_height = static_cast<std::int32_t>(read_u32(bytes, 22U));
    const auto planes = read_u16(bytes, 26U);
    const auto bpp = read_u16(bytes, 28U);
    const auto compression = read_u32(bytes, 30U);

    if (raw_width <= 0 || raw_height == 0
        || raw_height == std::numeric_limits<std::int32_t>::min()) {
        result.error = ImageIoError::InvalidDimensions;
        return result;
    }
    if (planes != 1U || (bpp != 24U && bpp != 32U) || compression != 0U) {
        result.error = ImageIoError::UnsupportedFormat;
        return result;
    }

    const auto width = static_cast<std::uint32_t>(raw_width);
    const auto height = static_cast<std::uint32_t>(raw_height < 0 ? -raw_height : raw_height);
    std::size_t pixel_count{};
    // The vector stores Rgba8 elements, so allocate width * height elements,
    // not width * height * sizeof(Rgba8) elements.
    if (!checked_image_size(width, height, 1U, pixel_count)) {
        result.error = ImageIoError::SizeOverflow;
        return result;
    }

    const std::uint64_t row_bits = static_cast<std::uint64_t>(width) * bpp;
    const std::uint64_t row_stride64 = ((row_bits + 31U) / 32U) * 4U;
    if (row_stride64 > std::numeric_limits<std::size_t>::max()) {
        result.error = ImageIoError::SizeOverflow;
        return result;
    }
    if (row_stride64 > std::numeric_limits<std::uint64_t>::max() / height) {
        result.error = ImageIoError::SizeOverflow;
        return result;
    }
    const auto row_stride = static_cast<std::size_t>(row_stride64);
    const auto source_bytes = row_stride64 * height;
    if (source_bytes > bytes.size() || pixel_offset > bytes.size()
        || source_bytes > bytes.size() - pixel_offset) {
        result.error = ImageIoError::InvalidPixelData;
        return result;
    }

    try {
        result.image.width = raw_width;
        result.image.height = static_cast<std::int32_t>(height);
        result.image.pixels.resize(pixel_count);
        const auto source_bpp = static_cast<std::size_t>(bpp / 8U);
        const bool top_down = raw_height < 0;
        for (std::uint32_t y = 0; y < height; ++y) {
            const auto source_y = top_down ? y : (height - 1U - y);
            const auto row_offset = pixel_offset + static_cast<std::size_t>(source_y) * row_stride;
            for (std::uint32_t x = 0; x < width; ++x) {
                const auto source = row_offset + static_cast<std::size_t>(x) * source_bpp;
                auto& pixel = result.image.pixels[static_cast<std::size_t>(y) * width + x];
                pixel.b = bytes[source];
                pixel.g = bytes[source + 1U];
                pixel.r = bytes[source + 2U];
                pixel.a = bpp == 32U ? bytes[source + 3U] : 255U;
            }
        }
    } catch (const std::bad_alloc&) {
        result.image = {};
        result.error = ImageIoError::AllocationFailure;
    } catch (const std::length_error&) {
        result.image = {};
        result.error = ImageIoError::AllocationFailure;
    }
    return result;
}

ImageWriteResult encode_bmp(const ImageData& image, std::uint16_t bits_per_pixel) {
    ImageWriteResult result{};
    if (!image.is_valid()) {
        result.error = ImageIoError::InvalidDimensions;
        return result;
    }
    if (bits_per_pixel != 24U && bits_per_pixel != 32U) {
        result.error = ImageIoError::UnsupportedFormat;
        return result;
    }

    const auto width = static_cast<std::uint32_t>(image.width);
    const auto height = static_cast<std::uint32_t>(image.height);
    const std::uint64_t row_bits = static_cast<std::uint64_t>(width) * bits_per_pixel;
    const std::uint64_t row_stride = ((row_bits + 31U) / 32U) * 4U;
    if (row_stride > std::numeric_limits<std::uint64_t>::max() / height) {
        result.error = ImageIoError::SizeOverflow;
        return result;
    }
    const std::uint64_t pixel_bytes = row_stride * height;
    if (pixel_bytes > std::numeric_limits<std::uint64_t>::max() - 54U) {
        result.error = ImageIoError::SizeOverflow;
        return result;
    }
    const std::uint64_t file_size = 54U + pixel_bytes;
    if (file_size > std::numeric_limits<std::uint32_t>::max()
        || file_size > std::numeric_limits<std::size_t>::max()) {
        result.error = ImageIoError::SizeOverflow;
        return result;
    }

    try {
        result.bytes.assign(static_cast<std::size_t>(file_size), 0U);
        result.bytes[0] = 'B';
        result.bytes[1] = 'M';
        write_u32(result.bytes, 2U, static_cast<std::uint32_t>(file_size));
        write_u32(result.bytes, 10U, 54U);
        write_u32(result.bytes, 14U, 40U);
        write_u32(result.bytes, 18U, width);
        write_u32(result.bytes, 22U, height);
        write_u16(result.bytes, 26U, 1U);
        write_u16(result.bytes, 28U, bits_per_pixel);
        write_u32(result.bytes, 30U, 0U);
        write_u32(result.bytes, 34U, static_cast<std::uint32_t>(pixel_bytes));

        const auto bytes_per_pixel = static_cast<std::size_t>(bits_per_pixel / 8U);
        for (std::uint32_t y = 0; y < height; ++y) {
            const auto destination_y = height - 1U - y;
            const auto row_offset = 54U + static_cast<std::size_t>(destination_y * row_stride);
            for (std::uint32_t x = 0; x < width; ++x) {
                const auto& pixel = image.pixels[static_cast<std::size_t>(y) * width + x];
                const auto destination = row_offset + static_cast<std::size_t>(x) * bytes_per_pixel;
                result.bytes[destination] = pixel.b;
                result.bytes[destination + 1U] = pixel.g;
                result.bytes[destination + 2U] = pixel.r;
                if (bits_per_pixel == 32U)
                    result.bytes[destination + 3U] = pixel.a;
            }
        }
    } catch (const std::bad_alloc&) {
        result.bytes.clear();
        result.error = ImageIoError::AllocationFailure;
    } catch (const std::length_error&) {
        result.bytes.clear();
        result.error = ImageIoError::AllocationFailure;
    }
    return result;
}

} // namespace sx::texture
