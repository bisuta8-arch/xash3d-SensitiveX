#pragma once
#include "texture/texture_edit_buffer.hpp"
#include "texture/texture_selection.hpp"
#include <cstdint>
namespace sx::texture {
enum class BrushShape : std::uint8_t { Circle = 0, Square };
struct BrushSettings {
    BrushShape shape{BrushShape::Circle};
    std::uint16_t diameter{1};
    std::uint8_t opacity{255};
    Rgba8 color{};
    bool eraser{};
};
class BrushEngine {
public:
    [[nodiscard]] static TextureEditError paint_stamp(TextureEditBuffer& target,
        std::int32_t center_x, std::int32_t center_y, const BrushSettings& settings,
        const TextureSelection* selection = nullptr);
};
} // namespace sx::texture
