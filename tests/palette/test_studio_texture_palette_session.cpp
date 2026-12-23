#include "palette/studio_texture_palette_session.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

int main()
{
    std::vector<sx::model::StudioTextureV10> textures(2);
    textures[0].name[0] = 'A';
    textures[1].name[0] = 'B';
    textures[0].width = 2;
    textures[1].width = 4;
    textures[0].indexed_pixels = {1, 2};
    textures[1].indexed_pixels = {3, 4, 5, 6};

    for (std::size_t i = 0; i < textures[0].palette_rgb.size(); ++i)
    {
        textures[0].palette_rgb[i] = static_cast<std::uint8_t>(i % 251);
        textures[1].palette_rgb[i] = static_cast<std::uint8_t>((i + 17) % 251);
    }

    const auto pixels0 = textures[0].indexed_pixels;
    const auto pixels1 = textures[1].indexed_pixels;
    const auto name0 = textures[0].name;
    const auto flags1 = textures[1].flags;
    const auto original0 = textures[0].palette_rgb;

    sx::palette::StudioTexturePaletteSession session;
    if (!session.bind(textures) || !session.is_bound()
        || session.texture_count() != 2)
        return 1;

    if (session.palette(0) == nullptr || session.palette(1) == nullptr
        || session.palette(2) != nullptr)
        return 2;

    if (!session.set_color(0, 7, sx::palette::PaletteColor{10, 20, 30}))
        return 3;
    if (textures[0].palette_rgb[21] != 10
        || textures[0].palette_rgb[22] != 20
        || textures[0].palette_rgb[23] != 30)
        return 4;
    if (textures[1].palette_rgb[21] == 10
        && textures[1].palette_rgb[22] == 20
        && textures[1].palette_rgb[23] == 30)
        return 5;
    if (!session.is_modified(0) || session.is_modified(1))
        return 6;

    if (!session.reset_palette(0) || textures[0].palette_rgb != original0
        || session.is_modified(0))
        return 7;

    if (session.set_color(2, 0, sx::palette::PaletteColor{1, 2, 3})
        || session.set_color(0, 256, sx::palette::PaletteColor{1, 2, 3}))
        return 8;

    if (textures[0].indexed_pixels != pixels0
        || textures[1].indexed_pixels != pixels1
        || textures[0].name != name0
        || textures[1].flags != flags1)
        return 9;

    session.unbind();
    if (session.is_bound() || session.texture_count() != 0
        || session.palette(0) != nullptr)
        return 10;

    return 0;
}
