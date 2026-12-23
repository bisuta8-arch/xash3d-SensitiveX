#include "model/studio_texture.hpp"
#include "palette/studio_texture_palette_adapter.hpp"

int main()
{
    sx::model::StudioTextureV10 texture{};
    texture.width = 2;
    texture.height = 1;
    texture.indexed_pixels = {3, 255};

    for (std::size_t i = 0; i < texture.palette_rgb.size(); ++i)
        texture.palette_rgb[i] = static_cast<std::uint8_t>(i % 256);

    const auto original_pixels = texture.indexed_pixels;
    const auto original_name = texture.name;
    const auto original_flags = texture.flags;

    auto palette = sx::palette::palette_from_studio_texture(texture);

    if (palette.color(1).r != texture.palette_rgb[3]
        || palette.color(1).g != texture.palette_rgb[4]
        || palette.color(1).b != texture.palette_rgb[5])
        return 1;

    if (!palette.set_color(1, sx::palette::PaletteColor{12, 34, 56}))
        return 2;

    sx::palette::apply_palette_to_studio_texture(palette, texture);

    if (texture.palette_rgb[3] != 12
        || texture.palette_rgb[4] != 34
        || texture.palette_rgb[5] != 56)
        return 3;

    if (texture.indexed_pixels != original_pixels)
        return 4;

    if (texture.name != original_name || texture.flags != original_flags)
        return 5;

    const auto round_trip = sx::palette::palette_from_studio_texture(texture);
    if (round_trip != palette)
        return 6;

    return 0;
}
