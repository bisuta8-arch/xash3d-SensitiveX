#pragma once

#include "texture/image_io.hpp"

namespace sx::texture {

[[nodiscard]] ImageIoResult decode_bmp(
    std::span<const std::uint8_t> bytes);

[[nodiscard]] ImageWriteResult encode_bmp(
    const ImageData& image,
    std::uint16_t bits_per_pixel = 32);

} // namespace sx::texture
