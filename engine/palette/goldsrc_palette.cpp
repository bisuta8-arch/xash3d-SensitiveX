#include "palette/goldsrc_palette.hpp"

#include <stdexcept>

namespace sx::palette
{

const PaletteColor& GoldSrcPalette::color(std::size_t index) const
{
    return colors_.at(index);
}

bool GoldSrcPalette::set_color(
    std::size_t index,
    PaletteColor value) noexcept
{
    if (index >= kPaletteColorCount)
        return false;

    colors_[index] = value;
    return true;
}

const GoldSrcPalette::Storage& GoldSrcPalette::colors() const noexcept
{
    return colors_;
}

GoldSrcPalette GoldSrcPalette::from_rgb(const RgbStorage& rgb)
{
    GoldSrcPalette palette{};

    for (std::size_t i = 0; i < kPaletteColorCount; ++i)
    {
        palette.colors_[i] = {
            rgb[i * 3],
            rgb[i * 3 + 1],
            rgb[i * 3 + 2]
        };
    }

    return palette;
}

GoldSrcPalette::RgbStorage GoldSrcPalette::to_rgb() const noexcept
{
    RgbStorage rgb{};

    for (std::size_t i = 0; i < kPaletteColorCount; ++i)
    {
        rgb[i * 3] = colors_[i].r;
        rgb[i * 3 + 1] = colors_[i].g;
        rgb[i * 3 + 2] = colors_[i].b;
    }

    return rgb;
}

} // namespace sx::palette
