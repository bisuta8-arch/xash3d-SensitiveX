#include "palette/studio_texture_palette_adapter.hpp"

namespace sx::palette
{

GoldSrcPalette palette_from_studio_texture(
    const sx::model::StudioTextureV10& texture)
{
    return GoldSrcPalette::from_rgb(texture.palette_rgb);
}

void apply_palette_to_studio_texture(
    const GoldSrcPalette& palette,
    sx::model::StudioTextureV10& texture) noexcept
{
    texture.palette_rgb = palette.to_rgb();
}

} // namespace sx::palette
