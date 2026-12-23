#include "texture/image_io.hpp"
#include "texture/bmp_codec.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>

namespace sx::texture {

bool ImageData::is_valid() const noexcept {
    if (width <= 0 || height <= 0) return false;
    const auto w = static_cast<std::size_t>(width);
    const auto h = static_cast<std::size_t>(height);
    if (h > std::numeric_limits<std::size_t>::max() / w) return false;
    return pixels.size() == w * h;
}

ImageIoResult decode_image(std::span<const std::uint8_t> bytes, ImageFormat format) {
    if (format == ImageFormat::Auto) {
        if (bytes.size() >= 2U && bytes[0] == 'B' && bytes[1] == 'M')
            return decode_bmp(bytes);
        return ImageIoResult{{}, ImageIoError::UnsupportedFormat};
    }
    if (format == ImageFormat::Bmp) return decode_bmp(bytes);
    return ImageIoResult{{}, ImageIoError::UnsupportedFormat};
}

ImageWriteResult encode_image(const ImageData& image, ImageFormat format) {
    if (format == ImageFormat::Bmp) return encode_bmp(image);
    return ImageWriteResult{{}, ImageIoError::UnsupportedFormat};
}

} // namespace sx::texture
