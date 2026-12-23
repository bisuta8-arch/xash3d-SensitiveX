#pragma once

#include "texture/texture_document.hpp"

#include <cstdint>
#include <span>
#include <vector>

namespace sx::texture {

enum class ImageFormat : std::uint8_t {
    Auto = 0,
    Bmp,
    Png,
    Tga
};

enum class ImageIoError : std::uint8_t {
    None = 0,
    UnsupportedFormat,
    InvalidHeader,
    InvalidDimensions,
    InvalidPixelData,
    SizeOverflow,
    AllocationFailure
};

struct ImageData {
    std::int32_t width{};
    std::int32_t height{};
    std::vector<Rgba8> pixels{};

    [[nodiscard]] bool is_valid() const noexcept;
};

struct ImageIoResult {
    ImageData image{};
    ImageIoError error{ImageIoError::None};

    [[nodiscard]] bool has_value() const noexcept {
        return error == ImageIoError::None;
    }
    [[nodiscard]] explicit operator bool() const noexcept {
        return has_value();
    }
};

struct ImageWriteResult {
    std::vector<std::uint8_t> bytes{};
    ImageIoError error{ImageIoError::None};

    [[nodiscard]] bool has_value() const noexcept {
        return error == ImageIoError::None;
    }
    [[nodiscard]] explicit operator bool() const noexcept {
        return has_value();
    }
};

// Decodes encoded image bytes into the editor's RGBA8 pixel format.
[[nodiscard]] ImageIoResult decode_image(
    std::span<const std::uint8_t> bytes,
    ImageFormat format = ImageFormat::Auto);

// Encodes RGBA8 pixels into the requested image format.
[[nodiscard]] ImageWriteResult encode_image(
    const ImageData& image,
    ImageFormat format);

} // namespace sx::texture
