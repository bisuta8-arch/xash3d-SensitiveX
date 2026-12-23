#pragma once
#include "texture/texture_document.hpp"
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace sx::texture {

enum class TextureEditError : std::uint8_t {
    None = 0, InvalidDocument, OutOfBounds, InvalidHistoryState, AllocationFailure
};

class TextureEditBuffer {
public:
    explicit TextureEditBuffer(const TextureDocument& document);

    [[nodiscard]] bool is_valid() const noexcept { return valid_; }
    [[nodiscard]] std::int32_t width() const noexcept { return width_; }
    [[nodiscard]] std::int32_t height() const noexcept { return height_; }
    [[nodiscard]] std::span<const Rgba8> pixels() const noexcept { return pixels_; }
    [[nodiscard]] bool is_dirty() const noexcept;

    [[nodiscard]] TextureEditError set_pixel(std::int32_t x, std::int32_t y, Rgba8 color);
    [[nodiscard]] TextureEditError fill(Rgba8 color);
    [[nodiscard]] TextureEditError replace_color(Rgba8 from, Rgba8 to);
    [[nodiscard]] TextureEditError flip_horizontal();
    [[nodiscard]] TextureEditError replace_pixels(std::span<const Rgba8> pixels);
    [[nodiscard]] TextureEditError undo();
    [[nodiscard]] TextureEditError redo();

private:
    [[nodiscard]] TextureEditError commit(std::vector<Rgba8>&& next);
    [[nodiscard]] std::size_t pixel_index(std::int32_t x, std::int32_t y) const noexcept;

    std::int32_t width_{};
    std::int32_t height_{};
    std::vector<Rgba8> original_{};
    std::vector<Rgba8> pixels_{};
    std::vector<std::vector<Rgba8>> undo_stack_{};
    std::vector<std::vector<Rgba8>> redo_stack_{};
    bool valid_{};
};

} // namespace sx::texture
