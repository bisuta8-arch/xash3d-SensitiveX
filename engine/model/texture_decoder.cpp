#include "model/texture_decoder.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>
#include <vector>
namespace sx::model {
TextureDecodeResult decode_studio_textures_v10(std::span<const StudioTextureV10> textures) {
    TextureDecodeResult result{};
    try { result.textures.reserve(textures.size()); }
    catch (const std::bad_alloc&) { result.error=TextureDecodeError::AllocationFailure; return result; }
    catch (const std::length_error&) { result.error=TextureDecodeError::AllocationFailure; return result; }

    const std::vector<StudioRgba8> output_probe{};
    constexpr auto max_vector_elements =
        static_cast<std::uint64_t>(std::numeric_limits<std::ptrdiff_t>::max())
        / sizeof(StudioRgba8);
    for (const auto& source : textures) {
        if (source.width<=0 || source.height<=0) {
            result.error=TextureDecodeError::InvalidDimensions; result.textures.clear(); return result;
        }
        const auto width=static_cast<std::uint64_t>(source.width);
        const auto height=static_cast<std::uint64_t>(source.height);
        if (width>std::numeric_limits<std::uint64_t>::max()/height) {
            result.error=TextureDecodeError::OutputSizeOverflow; result.textures.clear(); return result;
        }
        const auto pixel_count=width*height;
        if (pixel_count>static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()/sizeof(StudioRgba8))
            || pixel_count>static_cast<std::uint64_t>(output_probe.max_size())
            || pixel_count>max_vector_elements) {
            result.error=TextureDecodeError::OutputSizeOverflow; result.textures.clear(); return result;
        }
        if (pixel_count!=source.indexed_pixels.size()) {
            result.error=TextureDecodeError::PixelCountMismatch; result.textures.clear(); return result;
        }

        DecodedStudioTextureV10 decoded{};
        decoded.name=source.name; decoded.flags=source.flags;
        decoded.width=source.width; decoded.height=source.height;
        try { decoded.rgba_pixels.resize(static_cast<std::size_t>(pixel_count)); }
        catch (const std::bad_alloc&) { result.error=TextureDecodeError::AllocationFailure; result.textures.clear(); return result; }
        catch (const std::length_error&) { result.error=TextureDecodeError::AllocationFailure; result.textures.clear(); return result; }

        const bool masked=(source.flags&kStudioTextureFlagMasked)!=0U;
        for (std::size_t i=0;i<source.indexed_pixels.size();++i) {
            const auto index=source.indexed_pixels[i];
            const auto offset=static_cast<std::size_t>(index)*3U;
            auto& pixel=decoded.rgba_pixels[i];
            pixel.r=source.palette_rgb[offset];
            pixel.g=source.palette_rgb[offset+1U];
            pixel.b=source.palette_rgb[offset+2U];
            pixel.a=(masked&&index==kStudioTransparentPaletteIndex)?0U:255U;
        }
        try { result.textures.push_back(std::move(decoded)); }
        catch (const std::bad_alloc&) { result.error=TextureDecodeError::AllocationFailure; result.textures.clear(); return result; }
        catch (const std::length_error&) { result.error=TextureDecodeError::AllocationFailure; result.textures.clear(); return result; }
    }
    return result;
}
} // namespace sx::model
