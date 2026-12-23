#include "model/texture_reader.hpp"
#include "foundation/byte_reader.hpp"
#include "model/studio_header.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <utility>
namespace sx::model {
namespace {
const SectionRange* find_texture_range(const SectionDirectory& directory) noexcept {
    for (std::size_t i=0;i<directory.section_count;++i)
        if (directory.sections[i].kind==SectionKind::Textures) return &directory.sections[i];
    return nullptr;
}
}
TextureReadResult read_studio_textures_v10(std::span<const std::byte> file_data,
    std::int32_t declared_file_length, const StudioHeaderV10& header,
    const SectionDirectory& directory) {
    TextureReadResult result{};
    if (!directory || directory.section_count>directory.sections.size()) {
        result.error=TextureReadError::InvalidDirectory; return result;
    }
    if (header.num_textures<0) { result.error=TextureReadError::InvalidDirectory; return result; }
    if (declared_file_length < static_cast<std::int32_t>(kStudioHeaderV10Size)) {
        result.error=TextureReadError::InvalidFileLength; return result;
    }
    const auto file_length=static_cast<std::uint64_t>(declared_file_length);
    if (file_length>file_data.size()) { result.error=TextureReadError::FileTooSmall; return result; }
    const auto* range=find_texture_range(directory);
    if (header.num_textures==0) return result;
    if (!range) {
        result.error=TextureReadError::MissingTextureSection; return result;
    }
    if (range->offset<kStudioHeaderV10Size || range->count!=static_cast<std::uint64_t>(header.num_textures)
        || range->offset>file_length || range->size>file_length-range->offset
        || range->size!=static_cast<std::uint64_t>(header.num_textures)*kStudioTextureV10Size) {
        result.error=TextureReadError::InvalidDirectory; return result;
    }
    try { result.textures.reserve(static_cast<std::size_t>(header.num_textures)); }
    catch (const std::bad_alloc&) { result.error=TextureReadError::AllocationFailure; return result; }

    for (std::int32_t i=0;i<header.num_textures;++i) {
        const auto descriptor_offset=range->offset+static_cast<std::uint64_t>(i)*kStudioTextureV10Size;
        sx::foundation::ByteReader reader{file_data.subspan(static_cast<std::size_t>(descriptor_offset),kStudioTextureV10Size)};
        StudioTextureV10 texture{};
        for (auto& c:texture.name) {
            const auto value=reader.read_u8();
            if (!value) { result.error=TextureReadError::TruncatedDescriptor; result.textures.clear(); return result; }
            c=static_cast<char>(value.value);
        }
        const auto flags=reader.read_u32_le();
        const auto width=reader.read_i32_le();
        const auto height=reader.read_i32_le();
        const auto index=reader.read_i32_le();
        if (!flags || !width || !height || !index) {
            result.error=TextureReadError::TruncatedDescriptor; result.textures.clear(); return result;
        }
        texture.flags=flags.value; texture.width=width.value;
        texture.height=height.value; texture.data_index=index.value;
        if (texture.width<=0 || texture.height<=0) {
            result.error=TextureReadError::InvalidDimensions; result.textures.clear(); return result;
        }
        if (texture.data_index<static_cast<std::int32_t>(kStudioHeaderV10Size)) {
            result.error=TextureReadError::InvalidDataOffset; result.textures.clear(); return result;
        }
        const auto width_u=static_cast<std::uint64_t>(texture.width);
        const auto height_u=static_cast<std::uint64_t>(texture.height);
        if (width_u>std::numeric_limits<std::uint64_t>::max()/height_u) {
            result.error=TextureReadError::InvalidDimensions; result.textures.clear(); return result;
        }
        const auto pixel_count=width_u*height_u;
        const auto data_offset=static_cast<std::uint64_t>(texture.data_index);
        if (data_offset>file_length || pixel_count>file_length-data_offset) {
            result.error=TextureReadError::InvalidPixelRange; result.textures.clear(); return result;
        }
        const auto palette_offset=data_offset+pixel_count;
        if (kStudioPaletteRgbSize>file_length-palette_offset) {
            result.error=TextureReadError::InvalidPaletteRange; result.textures.clear(); return result;
        }
        if (pixel_count>static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())) {
            result.error=TextureReadError::AllocationFailure; result.textures.clear(); return result;
        }
        try {
            texture.indexed_pixels.resize(static_cast<std::size_t>(pixel_count));
        } catch (const std::bad_alloc&) {
            result.error=TextureReadError::AllocationFailure; result.textures.clear(); return result;
        }
        const auto pixels=file_data.subspan(static_cast<std::size_t>(data_offset),static_cast<std::size_t>(pixel_count));
        for (std::size_t p=0;p<pixels.size();++p)
            texture.indexed_pixels[p]=std::to_integer<std::uint8_t>(pixels[p]);
        const auto palette=file_data.subspan(static_cast<std::size_t>(palette_offset),kStudioPaletteRgbSize);
        for (std::size_t p=0;p<palette.size();++p)
            texture.palette_rgb[p]=std::to_integer<std::uint8_t>(palette[p]);
        try { result.textures.push_back(std::move(texture)); }
        catch (const std::bad_alloc&) {
            result.error=TextureReadError::AllocationFailure; result.textures.clear(); return result;
        }
    }
    return result;
}
} // namespace sx::model
