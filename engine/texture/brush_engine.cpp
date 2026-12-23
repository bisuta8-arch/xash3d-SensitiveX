#include "texture/brush_engine.hpp"
#include <algorithm>
#include <new>
#include <stdexcept>
#include <vector>
namespace sx::texture {
namespace {
std::uint8_t clamp_byte(double value) noexcept {
    return static_cast<std::uint8_t>(std::clamp(value, 0.0, 255.0) + 0.5);
}
Rgba8 source_over(Rgba8 dst, Rgba8 src, std::uint8_t opacity) noexcept {
    const double sa = (static_cast<double>(src.a) * opacity) / (255.0 * 255.0);
    const double da = static_cast<double>(dst.a) / 255.0;
    const double out_a = sa + da * (1.0 - sa);
    if (out_a <= 0.0) return {0, 0, 0, 0};
    const auto channel = [&](std::uint8_t d, std::uint8_t s) {
        return clamp_byte((s * sa + d * da * (1.0 - sa)) / out_a);
    };
    return {channel(dst.r, src.r), channel(dst.g, src.g),
            channel(dst.b, src.b), clamp_byte(out_a * 255.0)};
}
}
TextureEditError BrushEngine::paint_stamp(TextureEditBuffer& target,
    std::int32_t center_x, std::int32_t center_y, const BrushSettings& settings,
    const TextureSelection* selection) {
    if (!target.is_valid()) return TextureEditError::InvalidDocument;
    if (selection && (!selection->is_valid() || selection->width() != target.width()
        || selection->height() != target.height())) return TextureEditError::OutOfBounds;
    if (settings.diameter == 0 || settings.diameter > 256)
        return TextureEditError::OutOfBounds;
    if (settings.opacity == 0) return TextureEditError::None;
    if (settings.shape != BrushShape::Circle && settings.shape != BrushShape::Square)
        return TextureEditError::OutOfBounds;
    try {
        std::vector<Rgba8> next(target.pixels().begin(), target.pixels().end());
        const std::int32_t diameter = settings.diameter;
        const std::int64_t left = static_cast<std::int64_t>(center_x) - (diameter - 1) / 2;
        const std::int64_t top = static_cast<std::int64_t>(center_y) - (diameter - 1) / 2;
        const double radius = (static_cast<double>(diameter) - 1.0) / 2.0 + 0.001;
        const double radius_sq = radius * radius;
        for (std::int32_t by = 0; by < diameter; ++by) {
            const auto y = top + by;
            if (y < 0 || y >= target.height()) continue;
            for (std::int32_t bx = 0; bx < diameter; ++bx) {
                const auto x = left + bx;
                if (x < 0 || x >= target.width()) continue;
                if (settings.shape == BrushShape::Circle) {
                    const double stamp_center = static_cast<double>(diameter) / 2.0;
                    const double dx = (static_cast<double>(bx) + 0.5) - stamp_center;
                    const double dy = (static_cast<double>(by) + 0.5) - stamp_center;
                    if (dx * dx + dy * dy > radius_sq) continue;
                }
                if (selection && selection->has_selection()
                    && !selection->contains(static_cast<std::int32_t>(x), static_cast<std::int32_t>(y))) continue;
                const auto index = static_cast<std::size_t>(y) *
                    static_cast<std::size_t>(target.width()) + static_cast<std::size_t>(x);
                if (settings.eraser) {
                    const auto remaining = 255u - settings.opacity;
                    next[index].a = static_cast<std::uint8_t>(
                        (static_cast<unsigned>(next[index].a) * remaining + 127u) / 255u);
                } else {
                    next[index] = source_over(next[index], settings.color, settings.opacity);
                }
            }
        }
        return target.replace_pixels(next);
    } catch (const std::bad_alloc&) {
        return TextureEditError::AllocationFailure;
    } catch (const std::length_error&) {
        return TextureEditError::AllocationFailure;
    }
}
} // namespace sx::texture
