#pragma once
#include "model/studio_texture.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
namespace sx::model {
inline constexpr std::uint32_t kStudioTextureFlagMasked = 0x0040U;
inline constexpr std::uint8_t kStudioTransparentPaletteIndex = 255U;
struct StudioRgba8 { std::uint8_t r{}; std::uint8_t g{}; std::uint8_t b{}; std::uint8_t a{255}; };
struct DecodedStudioTextureV10 {
    std::array<char,64> name{};
    std::uint32_t flags{};
    std::int32_t width{};
    std::int32_t height{};
    std::vector<StudioRgba8> rgba_pixels{};
};
enum class TextureDecodeError : std::uint8_t {
    None = 0, InvalidDimensions, PixelCountMismatch, OutputSizeOverflow, AllocationFailure
};
struct TextureDecodeResult {
    std::vector<DecodedStudioTextureV10> textures{};
    TextureDecodeError error{TextureDecodeError::None};
    [[nodiscard]] bool has_value() const noexcept { return error == TextureDecodeError::None; }
    [[nodiscard]] explicit operator bool() const noexcept { return has_value(); }
};
// Converts indexed pixels to RGBA8. Masked textures use palette index 255 as transparent.
[[nodiscard]] TextureDecodeResult decode_studio_textures_v10(
    std::span<const StudioTextureV10> textures);
} // namespace sx::model
