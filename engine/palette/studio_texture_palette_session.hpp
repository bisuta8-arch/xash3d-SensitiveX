#pragma once

#include "model/studio_texture.hpp"
#include "palette/palette_manager.hpp"

#include <cstddef>
#include <vector>

namespace sx::palette
{

// Binds a palette manager to the textures owned by one loaded MDL session.
// Texture IDs are vector indices and are valid only for the lifetime of this binding.
// The vector must not be reordered, resized, or otherwise structurally changed while bound.
class StudioTexturePaletteSession
{
public:
    StudioTexturePaletteSession() = default;
    StudioTexturePaletteSession(const StudioTexturePaletteSession&) = delete;
    StudioTexturePaletteSession& operator=(const StudioTexturePaletteSession&) = delete;
    StudioTexturePaletteSession(StudioTexturePaletteSession&&) = delete;
    StudioTexturePaletteSession& operator=(StudioTexturePaletteSession&&) = delete;

    // Builds a new binding transactionally. On failure, the previous binding is preserved.
    [[nodiscard]] bool bind(std::vector<sx::model::StudioTextureV10>& textures);
    void unbind() noexcept;

    [[nodiscard]] bool is_bound() const noexcept { return textures_ != nullptr; }
    [[nodiscard]] std::size_t texture_count() const noexcept;

    [[nodiscard]] const GoldSrcPalette* palette(std::size_t texture_index) const noexcept;
    [[nodiscard]] bool is_modified(std::size_t texture_index) const noexcept;

    [[nodiscard]] bool set_palette(
        std::size_t texture_index,
        const GoldSrcPalette& palette);
    [[nodiscard]] bool set_color(
        std::size_t texture_index,
        std::size_t color_index,
        PaletteColor color);
    [[nodiscard]] bool reset_palette(std::size_t texture_index);

private:
    [[nodiscard]] bool contains_texture(std::size_t texture_index) const noexcept;
    [[nodiscard]] static TextureId texture_id(std::size_t texture_index) noexcept;
    void synchronize(std::size_t texture_index) noexcept;

    std::vector<sx::model::StudioTextureV10>* textures_{};
    GoldSrcPaletteManager manager_{};
};

} // namespace sx::palette
