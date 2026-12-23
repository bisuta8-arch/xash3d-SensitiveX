#include "model/studio_model_document.hpp"
#include "palette/studio_texture_palette_session.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>
namespace {
void write_i32(std::vector<std::byte>& bytes,std::size_t offset,std::int32_t value){const auto raw=static_cast<std::uint32_t>(value);for(std::size_t i=0;i<4;++i)bytes[offset+i]=static_cast<std::byte>((raw>>(i*8))&0xffu);}
std::vector<std::byte> make_one_texture_mdl(){constexpr std::size_t header_size=244,descriptor_size=80,pixel_offset=header_size+descriptor_size,file_size=pixel_offset+1+768;std::vector<std::byte> bytes(file_size);bytes[0]=std::byte{'I'};bytes[1]=std::byte{'D'};bytes[2]=std::byte{'S'};bytes[3]=std::byte{'T'};write_i32(bytes,4,10);write_i32(bytes,72,static_cast<std::int32_t>(file_size));write_i32(bytes,180,1);write_i32(bytes,184,static_cast<std::int32_t>(header_size));write_i32(bytes,188,static_cast<std::int32_t>(pixel_offset));bytes[header_size]=std::byte{'T'};write_i32(bytes,header_size+64,0);write_i32(bytes,header_size+68,1);write_i32(bytes,header_size+72,1);write_i32(bytes,header_size+76,static_cast<std::int32_t>(pixel_offset));bytes[pixel_offset]=std::byte{7};return bytes;}
std::vector<std::byte> make_zero_texture_mdl(){constexpr std::size_t file_size=244;std::vector<std::byte> bytes(file_size);bytes[0]=std::byte{'I'};bytes[1]=std::byte{'D'};bytes[2]=std::byte{'S'};bytes[3]=std::byte{'T'};write_i32(bytes,4,10);write_i32(bytes,72,static_cast<std::int32_t>(file_size));return bytes;}
}
int main(){using E=sx::model::StudioModelDocumentError; sx::model::StudioModelDocument document;
 const auto fail=[](int n){std::cerr<<"FAILED studio_model_document step "<<n<<'\n';return n;};
 if(document.is_loaded()||document.is_dirty()||document.header()!=nullptr||document.textures()!=nullptr||document.palette_session()!=nullptr)return fail(1);
 const auto mdl=make_one_texture_mdl();const auto initial=document.load(mdl);if(initial!=E::None){std::cerr<<"initial load error "<<static_cast<int>(initial)<<'\n';return fail(2);}
 if(!document.is_loaded()||document.is_dirty()||document.header()==nullptr||document.header()->num_textures!=1||document.textures()==nullptr||document.textures()->size()!=1||document.source_file_bytes().size()!=mdl.size()||document.palette_session()==nullptr)return fail(3);
 if(!document.palette_session()->set_color(0,5,sx::palette::PaletteColor{11,22,33}))return fail(4);
 if(!document.is_dirty())return fail(5);
 if(!document.palette_session()->reset_palette(0)||document.is_dirty())return fail(6);
 const std::array<std::byte,3> invalid{};if(document.load(invalid)!=E::HeaderReadFailed||!document.is_loaded()||document.textures()->size()!=1)return fail(7);
 auto malformed=mdl;write_i32(malformed,244+68,0);if(document.load(malformed)!=E::TextureReadFailed||!document.is_loaded()||document.textures()->size()!=1||document.is_dirty())return fail(8);
 auto bad_data_offset=mdl;write_i32(bad_data_offset,244+76,100);if(document.load(bad_data_offset)!=E::TextureReadFailed||!document.is_loaded()||document.textures()->size()!=1)return fail(9);
 const auto empty_mdl=make_zero_texture_mdl();const auto empty_result=document.load(empty_mdl);if(empty_result!=E::None){std::cerr<<"empty load error "<<static_cast<int>(empty_result)<<'\n';return fail(10);}
 if(!document.is_loaded()||document.is_dirty()||document.header()->num_textures!=0||!document.textures()->empty()||document.source_file_bytes().size()!=empty_mdl.size())return fail(10);
 if(document.load(mdl)!=E::None||!document.is_loaded()||document.textures()->size()!=1||document.is_dirty())return fail(11);
 document.close();if(document.is_loaded()||document.is_dirty()||!document.source_file_bytes().empty())return fail(12);return 0;
}
