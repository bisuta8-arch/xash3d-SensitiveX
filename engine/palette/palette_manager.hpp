#pragma once

#include "palette/goldsrc_palette.hpp"

#include <cstddef>
#include <cstdint>
#include <unordered_map>

namespace sx::palette
{

using TextureId = std::uint64_t;

class GoldSrcPaletteManager
{
public:
    bool register_texture(TextureId id, const GoldSrcPalette& palette);
    bool unregister_texture(TextureId id);

    [[nodiscard]] const GoldSrcPalette* get_palette(TextureId id) const noexcept;

    bool set_palette(TextureId id, const GoldSrcPalette& palette);
    bool set_color(TextureId id, std::size_t color_index, PaletteColor color);
    bool reset_palette(TextureId id);

    [[nodiscard]] bool is_modified(TextureId id) const noexcept;
    [[nodiscard]] bool contains(TextureId id) const noexcept;

    void clear() noexcept;

private:
    struct PaletteEntry
    {
        GoldSrcPalette original;
        GoldSrcPalette current;
    };

    std::unordered_map<TextureId, PaletteEntry> palettes_;
};

} // namespace sx::palette
