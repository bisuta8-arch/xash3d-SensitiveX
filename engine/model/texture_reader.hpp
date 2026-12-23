#pragma once
#include "model/section_directory.hpp"
#include "model/studio_texture.hpp"
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
namespace sx::model {
enum class TextureReadError : std::uint8_t {
    None = 0, MissingTextureSection, InvalidDirectory, InvalidFileLength,
    FileTooSmall, TruncatedDescriptor, InvalidDimensions, InvalidDataOffset,
    InvalidPixelRange, InvalidPaletteRange, AllocationFailure
};
struct TextureReadResult {
    std::vector<StudioTextureV10> textures{};
    TextureReadError error{TextureReadError::None};
    [[nodiscard]] bool has_value() const noexcept { return error == TextureReadError::None; }
    [[nodiscard]] explicit operator bool() const noexcept { return has_value(); }
};
// Texture data index is file-relative. Each classic v10 image is followed by
// a 256-entry RGB palette (768 bytes).
[[nodiscard]] TextureReadResult read_studio_textures_v10(
    std::span<const std::byte> file_data,
    std::int32_t declared_file_length,
    const StudioHeaderV10& header,
    const SectionDirectory& directory);
} // namespace sx::model
