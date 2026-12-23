#include "model/texture_decoder.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <limits>
namespace {
using namespace sx::model;
StudioTextureV10 make_texture(std::uint32_t flags=0U) {
    StudioTextureV10 t{}; t.width=2; t.height=2; t.flags=flags;
    t.indexed_pixels={0U,1U,255U,2U};
    t.palette_rgb[0]=10U;t.palette_rgb[1]=20U;t.palette_rgb[2]=30U;
    t.palette_rgb[3]=40U;t.palette_rgb[4]=50U;t.palette_rgb[5]=60U;
    t.palette_rgb[765]=70U;t.palette_rgb[766]=80U;t.palette_rgb[767]=90U;
    return t;
}
bool decodes_palette_to_rgba() {
    const std::array<StudioTextureV10,1> in{{make_texture()}};
    const auto r=decode_studio_textures_v10(in);
    return r&&r.textures.size()==1U&&r.textures[0].rgba_pixels.size()==4U
      &&r.textures[0].rgba_pixels[0].r==10U&&r.textures[0].rgba_pixels[0].g==20U
      &&r.textures[0].rgba_pixels[0].b==30U&&r.textures[0].rgba_pixels[0].a==255U
      &&r.textures[0].rgba_pixels[1].r==40U;
}
bool masked_index_255_is_transparent() {
    const std::array<StudioTextureV10,1> in{{make_texture(kStudioTextureFlagMasked)}};
    const auto r=decode_studio_textures_v10(in);
    return r&&r.textures[0].rgba_pixels[2].r==70U&&r.textures[0].rgba_pixels[2].g==80U
      &&r.textures[0].rgba_pixels[2].b==90U&&r.textures[0].rgba_pixels[2].a==0U
      &&r.textures[0].rgba_pixels[0].a==255U;
}
bool unmasked_index_255_stays_opaque() {
    const std::array<StudioTextureV10,1> in{{make_texture()}};
    const auto r=decode_studio_textures_v10(in);
    return r&&r.textures[0].rgba_pixels[2].a==255U;
}
bool rejects_pixel_count_mismatch() {
    auto t=make_texture();t.indexed_pixels.pop_back();
    const std::array<StudioTextureV10,1> in{{t}};
    const auto r=decode_studio_textures_v10(in);
    return !r&&r.error==TextureDecodeError::PixelCountMismatch;
}
bool rejects_invalid_dimensions() {
    auto t=make_texture();t.width=0;
    const std::array<StudioTextureV10,1> in{{t}};
    const auto r=decode_studio_textures_v10(in);
    return !r&&r.error==TextureDecodeError::InvalidDimensions;
}
bool rejects_output_size_overflow() {
    auto t=make_texture();t.width=std::numeric_limits<std::int32_t>::max();
    t.height=std::numeric_limits<std::int32_t>::max();t.indexed_pixels.clear();
    const std::array<StudioTextureV10,1> in{{t}};
    const auto r=decode_studio_textures_v10(in);
    return !r&&r.error==TextureDecodeError::OutputSizeOverflow;
}
bool accepts_empty_input() {
    const std::array<StudioTextureV10,0> in{};
    const auto r=decode_studio_textures_v10(in);
    return r&&r.textures.empty();
}
}
int main() {
    const std::array<std::pair<const char*,bool(*)()>,7> checks{{
      {"palette_to_rgba",decodes_palette_to_rgba},
      {"masked_index_255",masked_index_255_is_transparent},
      {"unmasked_index_255",unmasked_index_255_stays_opaque},
      {"pixel_count_mismatch",rejects_pixel_count_mismatch},
      {"invalid_dimensions",rejects_invalid_dimensions},
      {"output_size_overflow",rejects_output_size_overflow},
      {"empty_input",accepts_empty_input}
    }};
    bool passed=true;
    for (const auto& check:checks) {
        if (!check.second()) { std::fprintf(stderr,"FAILED: %s\\n",check.first); passed=false; }
    }
    return passed?0:1;
}
