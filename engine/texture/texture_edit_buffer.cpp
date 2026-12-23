#include "texture/texture_edit_buffer.hpp"
#include <algorithm>
#include <new>
#include <stdexcept>
#include <utility>

namespace sx::texture {

TextureEditBuffer::TextureEditBuffer(const TextureDocument& document)
    : width_(document.width), height_(document.height) {
    if (!document.is_valid()) return;
    try {
        original_ = document.original_pixels;
        pixels_ = document.original_pixels;
        valid_ = true;
    } catch (const std::bad_alloc&) {
        original_.clear();
        pixels_.clear();
    } catch (const std::length_error&) {
        original_.clear();
        pixels_.clear();
    }
}

bool TextureEditBuffer::is_dirty() const noexcept {
    return valid_ && pixels_ != original_;
}

std::size_t TextureEditBuffer::pixel_index(std::int32_t x, std::int32_t y) const noexcept {
    return static_cast<std::size_t>(y) * static_cast<std::size_t>(width_)
        + static_cast<std::size_t>(x);
}

TextureEditError TextureEditBuffer::commit(std::vector<Rgba8>&& next) {
    try {
        undo_stack_.push_back(pixels_);
        pixels_ = std::move(next);
        redo_stack_.clear();
        return TextureEditError::None;
    } catch (const std::bad_alloc&) {
        return TextureEditError::AllocationFailure;
    } catch (const std::length_error&) {
        return TextureEditError::AllocationFailure;
    }
}

TextureEditError TextureEditBuffer::set_pixel(std::int32_t x, std::int32_t y, Rgba8 color) {
    if (!valid_) return TextureEditError::InvalidDocument;
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return TextureEditError::OutOfBounds;
    try {
        auto next = pixels_;
        next[pixel_index(x, y)] = color;
        if (next == pixels_) return TextureEditError::None;
        return commit(std::move(next));
    } catch (const std::bad_alloc&) {
        return TextureEditError::AllocationFailure;
    } catch (const std::length_error&) {
        return TextureEditError::AllocationFailure;
    }
}

TextureEditError TextureEditBuffer::fill(Rgba8 color) {
    if (!valid_) return TextureEditError::InvalidDocument;
    try {
        auto next = pixels_;
        std::fill(next.begin(), next.end(), color);
        if (next == pixels_) return TextureEditError::None;
        return commit(std::move(next));
    } catch (const std::bad_alloc&) {
        return TextureEditError::AllocationFailure;
    } catch (const std::length_error&) {
        return TextureEditError::AllocationFailure;
    }
}

TextureEditError TextureEditBuffer::replace_color(Rgba8 from, Rgba8 to) {
    if (!valid_) return TextureEditError::InvalidDocument;
    if (from == to) return TextureEditError::None;
    try {
        auto next = pixels_;
        bool changed = false;
        for (auto& pixel : next) {
            if (pixel == from) { pixel = to; changed = true; }
        }
        if (!changed) return TextureEditError::None;
        return commit(std::move(next));
    } catch (const std::bad_alloc&) {
        return TextureEditError::AllocationFailure;
    } catch (const std::length_error&) {
        return TextureEditError::AllocationFailure;
    }
}

TextureEditError TextureEditBuffer::flip_horizontal() {
    if (!valid_) return TextureEditError::InvalidDocument;
    try {
        auto next = pixels_;
        for (std::int32_t y = 0; y < height_; ++y) {
            for (std::int32_t x = 0; x < width_ / 2; ++x) {
                const auto left = pixel_index(x, y);
                const auto right = pixel_index(width_ - 1 - x, y);
                std::swap(next[left], next[right]);
            }
        }
        if (next == pixels_) return TextureEditError::None;
        return commit(std::move(next));
    } catch (const std::bad_alloc&) {
        return TextureEditError::AllocationFailure;
    } catch (const std::length_error&) {
        return TextureEditError::AllocationFailure;
    }
}

TextureEditError TextureEditBuffer::replace_pixels(std::span<const Rgba8> replacement) {
    if (!valid_) return TextureEditError::InvalidDocument;
    if (replacement.size() != pixels_.size()) return TextureEditError::OutOfBounds;
    try {
        std::vector<Rgba8> next(replacement.begin(), replacement.end());
        if (next == pixels_) return TextureEditError::None;
        return commit(std::move(next));
    } catch (const std::bad_alloc&) { return TextureEditError::AllocationFailure; }
      catch (const std::length_error&) { return TextureEditError::AllocationFailure; }
}

TextureEditError TextureEditBuffer::undo() {
    if (!valid_) return TextureEditError::InvalidDocument;
    if (undo_stack_.empty()) return TextureEditError::InvalidHistoryState;
    try {
        redo_stack_.push_back(pixels_);
        pixels_ = std::move(undo_stack_.back());
        undo_stack_.pop_back();
        return TextureEditError::None;
    } catch (const std::bad_alloc&) {
        return TextureEditError::AllocationFailure;
    } catch (const std::length_error&) {
        return TextureEditError::AllocationFailure;
    }
}

TextureEditError TextureEditBuffer::redo() {
    if (!valid_) return TextureEditError::InvalidDocument;
    if (redo_stack_.empty()) return TextureEditError::InvalidHistoryState;
    try {
        undo_stack_.push_back(pixels_);
        pixels_ = std::move(redo_stack_.back());
        redo_stack_.pop_back();
        return TextureEditError::None;
    } catch (const std::bad_alloc&) {
        return TextureEditError::AllocationFailure;
    } catch (const std::length_error&) {
        return TextureEditError::AllocationFailure;
    }
}

} // namespace sx::texture
