#include "palette/studio_texture_palette_session.hpp"

#include "palette/studio_texture_palette_adapter.hpp"

#include <cstdint>
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>

namespace sx::palette
{

bool StudioTexturePaletteSession::bind(
    std::vector<sx::model::StudioTextureV10>& textures)
{
    if (textures.size() > static_cast<std::size_t>(
            std::numeric_limits<TextureId>::max()))
        return false;

    try
    {
        GoldSrcPaletteManager next_manager;
        for (std::size_t i = 0; i < textures.size(); ++i)
        {
            const auto palette = palette_from_studio_texture(textures[i]);
            if (!next_manager.register_texture(texture_id(i), palette))
                return false;
        }

        manager_ = std::move(next_manager);
        textures_ = &textures;
        return true;
    }
    catch (const std::bad_alloc&)
    {
        return false;
    }
    catch (const std::length_error&)
    {
        return false;
    }
}

void StudioTexturePaletteSession::unbind() noexcept
{
    manager_.clear();
    textures_ = nullptr;
}

std::size_t StudioTexturePaletteSession::texture_count() const noexcept
{
    return textures_ == nullptr ? 0 : textures_->size();
}

const GoldSrcPalette* StudioTexturePaletteSession::palette(
    std::size_t texture_index) const noexcept
{
    if (!contains_texture(texture_index))
        return nullptr;
    return manager_.get_palette(texture_id(texture_index));
}

bool StudioTexturePaletteSession::is_modified(
    std::size_t texture_index) const noexcept
{
    return contains_texture(texture_index)
        && manager_.is_modified(texture_id(texture_index));
}

bool StudioTexturePaletteSession::set_palette(
    std::size_t texture_index,
    const GoldSrcPalette& palette_value)
{
    if (!contains_texture(texture_index))
        return false;
    if (!manager_.set_palette(texture_id(texture_index), palette_value))
        return false;

    synchronize(texture_index);
    return true;
}

bool StudioTexturePaletteSession::set_color(
    std::size_t texture_index,
    std::size_t color_index,
    PaletteColor color)
{
    if (!contains_texture(texture_index))
        return false;
    if (!manager_.set_color(texture_id(texture_index), color_index, color))
        return false;

    synchronize(texture_index);
    return true;
}

bool StudioTexturePaletteSession::reset_palette(std::size_t texture_index)
{
    if (!contains_texture(texture_index))
        return false;
    if (!manager_.reset_palette(texture_id(texture_index)))
        return false;

    synchronize(texture_index);
    return true;
}

bool StudioTexturePaletteSession::contains_texture(
    std::size_t texture_index) const noexcept
{
    return textures_ != nullptr && texture_index < textures_->size()
        && manager_.contains(texture_id(texture_index));
}

TextureId StudioTexturePaletteSession::texture_id(
    std::size_t texture_index) noexcept
{
    return static_cast<TextureId>(texture_index);
}

void StudioTexturePaletteSession::synchronize(
    std::size_t texture_index) noexcept
{
    const auto* current = manager_.get_palette(texture_id(texture_index));
    if (current != nullptr && textures_ != nullptr
        && texture_index < textures_->size())
    {
        apply_palette_to_studio_texture(*current, (*textures_)[texture_index]);
    }
}

} // namespace sx::palette
