#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace sx::palette
{

inline constexpr std::size_t kPaletteColorCount = 256;
inline constexpr std::size_t kPaletteRgbSize = kPaletteColorCount * 3;

struct PaletteColor
{
    std::uint8_t r{};
    std::uint8_t g{};
    std::uint8_t b{};

    friend bool operator==(const PaletteColor&, const PaletteColor&) = default;
};

class GoldSrcPalette
{
public:
    using Storage = std::array<PaletteColor, kPaletteColorCount>;
    using RgbStorage = std::array<std::uint8_t, kPaletteRgbSize>;

    [[nodiscard]] const PaletteColor& color(std::size_t index) const;
    bool set_color(std::size_t index, PaletteColor value) noexcept;

    [[nodiscard]] const Storage& colors() const noexcept;

    [[nodiscard]] static GoldSrcPalette from_rgb(const RgbStorage& rgb);
    [[nodiscard]] RgbStorage to_rgb() const noexcept;

    friend bool operator==(const GoldSrcPalette&, const GoldSrcPalette&) = default;

private:
    Storage colors_{};
};

} // namespace sx::palette
