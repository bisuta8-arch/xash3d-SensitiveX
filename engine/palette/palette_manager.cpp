#include "palette/palette_manager.hpp"

#include <utility>

namespace sx::palette
{

bool GoldSrcPaletteManager::register_texture(
    TextureId id,
    const GoldSrcPalette& palette)
{
    PaletteEntry entry{palette, palette};
    return palettes_.try_emplace(id, std::move(entry)).second;
}

bool GoldSrcPaletteManager::unregister_texture(TextureId id)
{
    return palettes_.erase(id) != 0;
}

const GoldSrcPalette* GoldSrcPaletteManager::get_palette(
    TextureId id) const noexcept
{
    const auto it = palettes_.find(id);
    return it == palettes_.end() ? nullptr : &it->second.current;
}

bool GoldSrcPaletteManager::set_palette(
    TextureId id,
    const GoldSrcPalette& palette)
{
    const auto it = palettes_.find(id);
    if (it == palettes_.end())
        return false;

    it->second.current = palette;
    return true;
}

bool GoldSrcPaletteManager::set_color(
    TextureId id,
    std::size_t color_index,
    PaletteColor color)
{
    const auto it = palettes_.find(id);
    if (it == palettes_.end())
        return false;

    return it->second.current.set_color(color_index, color);
}

bool GoldSrcPaletteManager::reset_palette(TextureId id)
{
    const auto it = palettes_.find(id);
    if (it == palettes_.end())
        return false;

    it->second.current = it->second.original;
    return true;
}

bool GoldSrcPaletteManager::is_modified(TextureId id) const noexcept
{
    const auto it = palettes_.find(id);
    return it != palettes_.end()
        && it->second.current != it->second.original;
}

bool GoldSrcPaletteManager::contains(TextureId id) const noexcept
{
    return palettes_.contains(id);
}

void GoldSrcPaletteManager::clear() noexcept
{
    palettes_.clear();
}

} // namespace sx::palette
