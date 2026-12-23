#pragma once

#include "model/studio_texture.hpp"
#include "palette/goldsrc_palette.hpp"

namespace sx::palette
{

// Copies only the RGB palette. Indexed pixels and texture metadata are untouched.
[[nodiscard]] GoldSrcPalette palette_from_studio_texture(
    const sx::model::StudioTextureV10& texture);

// Writes only the RGB palette back to the model texture.
void apply_palette_to_studio_texture(
    const GoldSrcPalette& palette,
    sx::model::StudioTextureV10& texture) noexcept;

} // namespace sx::palette
