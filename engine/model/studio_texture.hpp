#pragma once
#include <array>
#include <cstdint>
#include <vector>
namespace sx::model {
inline constexpr std::uint64_t kStudioTextureV10Size = 80;
inline constexpr std::size_t kStudioPaletteColorCount = 256;
inline constexpr std::size_t kStudioPaletteRgbSize = kStudioPaletteColorCount * 3;
struct StudioTextureV10 {
    std::array<char,64> name{};
    std::uint32_t flags{};
    std::int32_t width{};
    std::int32_t height{};
    std::int32_t data_index{};
    std::vector<std::uint8_t> indexed_pixels{};
    std::array<std::uint8_t,kStudioPaletteRgbSize> palette_rgb{};
};
} // namespace sx::model
