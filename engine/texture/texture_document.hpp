#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace sx::texture {

struct Rgba8 {
    std::uint8_t r{};
    std::uint8_t g{};
    std::uint8_t b{};
    std::uint8_t a{255};
    friend bool operator==(const Rgba8&, const Rgba8&) = default;
};

struct TextureDocument {
    std::array<char, 64> name{};
    std::uint32_t source_flags{};
    std::int32_t width{};
    std::int32_t height{};
    std::vector<Rgba8> original_pixels{};

    [[nodiscard]] bool is_valid() const noexcept;
    [[nodiscard]] std::span<const Rgba8> pixels() const noexcept {
        return original_pixels;
    }
};

} // namespace sx::texture
