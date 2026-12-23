#include "texture/texture_selection.hpp"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>

namespace sx::texture {

TextureSelection::TextureSelection(std::int32_t width, std::int32_t height)
    : width_(width), height_(height) {
    if (width <= 0 || height <= 0) return;
    const auto w = static_cast<std::size_t>(width);
    const auto h = static_cast<std::size_t>(height);
    if (h > std::numeric_limits<std::size_t>::max() / w) return;
    try {
        mask_.assign(w * h, 0);
        valid_ = true;
    } catch (const std::bad_alloc&) {
        mask_.clear();
    } catch (const std::length_error&) {
        mask_.clear();
    }
}

std::size_t TextureSelection::index(std::int32_t x, std::int32_t y) const noexcept {
    return static_cast<std::size_t>(y) * static_cast<std::size_t>(width_)
        + static_cast<std::size_t>(x);
}

bool TextureSelection::contains(std::int32_t x, std::int32_t y) const noexcept {
    return valid_ && active_ && x >= 0 && y >= 0 && x < width_ && y < height_
        && mask_[index(x, y)] != 0;
}

TextureEditError TextureSelection::select_rectangle(SelectionRect rect) {
    if (!valid_) return TextureEditError::InvalidDocument;
    try {
        std::vector<std::uint8_t> next(mask_.size(), 0);
        const std::int64_t left = rect.x;
        const std::int64_t top = rect.y;
        const std::int64_t right = left + static_cast<std::int64_t>(rect.width);
        const std::int64_t bottom = top + static_cast<std::int64_t>(rect.height);
        if (rect.width > 0 && rect.height > 0) {
            const auto x0 = std::max<std::int64_t>(0, left);
            const auto y0 = std::max<std::int64_t>(0, top);
            const auto x1 = std::min<std::int64_t>(width_, right);
            const auto y1 = std::min<std::int64_t>(height_, bottom);
            for (auto y = y0; y < y1; ++y)
                for (auto x = x0; x < x1; ++x)
                    next[index(static_cast<std::int32_t>(x), static_cast<std::int32_t>(y))] = 1;
        }
        mask_.swap(next);
        active_ = true;
        return TextureEditError::None;
    } catch (const std::bad_alloc&) {
        return TextureEditError::AllocationFailure;
    } catch (const std::length_error&) {
        return TextureEditError::AllocationFailure;
    }
}

TextureEditError TextureSelection::select_all() {
    if (!valid_) return TextureEditError::InvalidDocument;
    std::fill(mask_.begin(), mask_.end(), 1);
    active_ = true;
    return TextureEditError::None;
}

TextureEditError TextureSelection::invert() {
    if (!valid_) return TextureEditError::InvalidDocument;
    if (!active_) return select_all();
    for (auto& value : mask_) value = value == 0 ? 1 : 0;
    return TextureEditError::None;
}

void TextureSelection::clear() noexcept {
    std::fill(mask_.begin(), mask_.end(), 0);
    active_ = false;
}

TextureEditError TextureSelection::move_contents(TextureEditBuffer& target,
    std::int32_t offset_x, std::int32_t offset_y) {
    if (!valid_) return TextureEditError::InvalidDocument;
    if (!target.is_valid()) return TextureEditError::InvalidDocument;
    if (target.width() != width_ || target.height() != height_)
        return TextureEditError::OutOfBounds;
    if (!active_ || (offset_x == 0 && offset_y == 0))
        return TextureEditError::None;
    try {
        auto next_pixels = std::vector<Rgba8>(target.pixels().begin(), target.pixels().end());
        auto next_mask = mask_;
        const auto original = next_pixels;
        std::fill(next_mask.begin(), next_mask.end(), 0);

        for (std::int32_t y = 0; y < height_; ++y) {
            for (std::int32_t x = 0; x < width_; ++x) {
                const auto src = index(x, y);
                if (mask_[src] != 0) next_pixels[src] = Rgba8{0, 0, 0, 0};
            }
        }
        for (std::int32_t y = 0; y < height_; ++y) {
            for (std::int32_t x = 0; x < width_; ++x) {
                const auto src = index(x, y);
                if (mask_[src] == 0) continue;
                const auto dx = static_cast<std::int64_t>(x) + offset_x;
                const auto dy = static_cast<std::int64_t>(y) + offset_y;
                if (dx < 0 || dy < 0 || dx >= width_ || dy >= height_) continue;
                const auto dst = index(static_cast<std::int32_t>(dx), static_cast<std::int32_t>(dy));
                next_pixels[dst] = original[src];
                next_mask[dst] = 1;
            }
        }
        const auto result = target.replace_pixels(next_pixels);
        if (result != TextureEditError::None) return result;
        mask_.swap(next_mask);
        return TextureEditError::None;
    } catch (const std::bad_alloc&) {
        return TextureEditError::AllocationFailure;
    } catch (const std::length_error&) {
        return TextureEditError::AllocationFailure;
    }
}

} // namespace sx::texture
