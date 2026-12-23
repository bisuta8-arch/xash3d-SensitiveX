#include "model/texture_reader.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
namespace {
using namespace sx::model;
constexpr std::size_t descriptor=244,data=324,pixels=4,palette=data+pixels,file_size=palette+768;
using Buffer=std::array<std::byte,file_size>;
void put_u32(Buffer& b,std::size_t at,std::uint32_t v){for(std::size_t i=0;i<4;++i)b[at+i]=static_cast<std::byte>((v>>(8*i))&0xffU);}
void put_i32(Buffer& b,std::size_t at,std::int32_t v){put_u32(b,at,static_cast<std::uint32_t>(v));}
struct Fixture{Buffer bytes{};StudioHeaderV10 header{};SectionDirectory directory{};};
Fixture fixture(){Fixture f{};f.header.num_textures=1;f.directory.section_count=1;f.directory.sections[0]={SectionKind::Textures,descriptor,80,1};
 const char name[]="test_texture";for(std::size_t i=0;i<sizeof(name)-1;++i)f.bytes[descriptor+i]=static_cast<std::byte>(name[i]);
 put_u32(f.bytes,descriptor+64,0x40);put_i32(f.bytes,descriptor+68,2);put_i32(f.bytes,descriptor+72,2);put_i32(f.bytes,descriptor+76,data);
 f.bytes[data+0]=std::byte{0};f.bytes[data+1]=std::byte{1};f.bytes[data+2]=std::byte{2};f.bytes[data+3]=std::byte{3};
 f.bytes[palette]=std::byte{10};f.bytes[palette+1]=std::byte{20};f.bytes[palette+2]=std::byte{30};return f;}
bool reads_descriptor_pixels_palette(){const auto f=fixture();const auto r=read_studio_textures_v10(f.bytes,file_size,f.header,f.directory);
 return r&&r.textures.size()==1&&r.textures[0].width==2&&r.textures[0].height==2
 &&r.textures[0].indexed_pixels.size()==4&&r.textures[0].indexed_pixels[3]==3
 &&r.textures[0].palette_rgb[0]==10&&r.textures[0].palette_rgb[1]==20&&r.textures[0].palette_rgb[2]==30;}
bool rejects_zero_dimensions(){auto f=fixture();put_i32(f.bytes,descriptor+68,0);const auto r=read_studio_textures_v10(f.bytes,file_size,f.header,f.directory);return !r&&r.error==TextureReadError::InvalidDimensions;}
bool rejects_invalid_data_offset(){auto f=fixture();put_i32(f.bytes,descriptor+76,100);const auto r=read_studio_textures_v10(f.bytes,file_size,f.header,f.directory);return !r&&r.error==TextureReadError::InvalidDataOffset;}
bool rejects_truncated_pixels(){auto f=fixture();put_i32(f.bytes,descriptor+68,20);put_i32(f.bytes,descriptor+72,20);const auto r=read_studio_textures_v10(f.bytes,file_size,f.header,f.directory);return !r&&r.error==TextureReadError::InvalidPixelRange;}
bool rejects_truncated_palette(){auto f=fixture();put_i32(f.bytes,descriptor+76,file_size-4);const auto r=read_studio_textures_v10(f.bytes,file_size,f.header,f.directory);return !r&&r.error==TextureReadError::InvalidPaletteRange;}
bool rejects_invalid_directory_count(){auto f=fixture();f.directory.section_count=99;const auto r=read_studio_textures_v10(f.bytes,file_size,f.header,f.directory);return !r&&r.error==TextureReadError::InvalidDirectory;}
bool accepts_no_textures(){std::array<std::byte,244>b{};StudioHeaderV10 h{};SectionDirectory d{};d.error=SectionDirectoryError::None;const auto r=read_studio_textures_v10(b,244,h,d);return r&&r.textures.empty();}
}
int main(){return reads_descriptor_pixels_palette()&&rejects_zero_dimensions()&&rejects_invalid_data_offset()&&rejects_truncated_pixels()&&rejects_truncated_palette()&&rejects_invalid_directory_count()&&accepts_no_textures()?0:1;}
