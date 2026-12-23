#pragma once
#include "texture/texture_edit_buffer.hpp"
#include <cstdint>
#include <vector>

namespace sx::texture {

struct SelectionRect {
    std::int32_t x{};
    std::int32_t y{};
    std::int32_t width{};
    std::int32_t height{};
};

class TextureSelection {
public:
    TextureSelection(std::int32_t width, std::int32_t height);

    [[nodiscard]] bool is_valid() const noexcept { return valid_; }
    [[nodiscard]] bool has_selection() const noexcept { return active_; }
    [[nodiscard]] std::int32_t width() const noexcept { return width_; }
    [[nodiscard]] std::int32_t height() const noexcept { return height_; }
    [[nodiscard]] bool contains(std::int32_t x, std::int32_t y) const noexcept;
    [[nodiscard]] TextureEditError select_rectangle(SelectionRect rect);
    [[nodiscard]] TextureEditError select_all();
    [[nodiscard]] TextureEditError invert();
    void clear() noexcept;
    [[nodiscard]] TextureEditError move_contents(TextureEditBuffer& target,
        std::int32_t offset_x, std::int32_t offset_y);

private:
    [[nodiscard]] std::size_t index(std::int32_t x, std::int32_t y) const noexcept;
    std::int32_t width_{};
    std::int32_t height_{};
    std::vector<std::uint8_t> mask_{};
    bool valid_{};
    bool active_{};
};

} // namespace sx::texture
