#include "palette/palette_manager.hpp"

using namespace sx::palette;

int main()
{
    GoldSrcPaletteManager manager;
    GoldSrcPalette palette;

    if (!manager.register_texture(1, palette))
        return 1;

    if (!manager.contains(1) || manager.is_modified(1))
        return 2;

    if (!manager.set_color(1, 15, PaletteColor{255, 0, 0}))
        return 3;

    if (!manager.is_modified(1))
        return 4;

    const auto* current = manager.get_palette(1);
    if (current == nullptr || current->color(15) != PaletteColor{255, 0, 0})
        return 5;

    if (manager.set_color(1, 256, PaletteColor{0, 255, 0}))
        return 6;

    if (!manager.register_texture(2, palette) || manager.is_modified(2))
        return 7;

    if (!manager.set_color(1, 15, PaletteColor{}))
        return 8;

    if (manager.is_modified(1))
        return 9;

    if (!manager.set_color(1, 15, PaletteColor{255, 0, 0}))
        return 10;

    if (!manager.reset_palette(1) || manager.is_modified(1))
        return 11;

    if (manager.get_palette(1)->color(15) != PaletteColor{})
        return 12;

    if (!manager.unregister_texture(2) || manager.contains(2))
        return 13;

    if (manager.unregister_texture(2))
        return 14;

    return 0;
}
