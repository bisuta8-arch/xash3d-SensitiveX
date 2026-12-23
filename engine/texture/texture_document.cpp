#include "texture/texture_document.hpp"
#include <cstdint>
#include <limits>

namespace sx::texture {
bool TextureDocument::is_valid() const noexcept {
    if (width <= 0 || height <= 0) return false;
    const auto w = static_cast<std::uint64_t>(width);
    const auto h = static_cast<std::uint64_t>(height);
    if (w > std::numeric_limits<std::uint64_t>::max() / h) return false;
    return w * h == original_pixels.size();
}
} // namespace sx::texture
