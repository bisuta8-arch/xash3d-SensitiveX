#include "model/skin_family_reader.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
namespace {
using namespace sx::model;
constexpr std::size_t table=244, file_size=table+12;
using Buffer=std::array<std::byte,file_size>;
void put_i16(Buffer& b,std::size_t at,std::int16_t v) {
    const auto raw=static_cast<std::uint16_t>(v);
    b[at]=static_cast<std::byte>(raw&0xffU);
    b[at+1]=static_cast<std::byte>((raw>>8U)&0xffU);
}
StudioHeaderV10 header() {
    StudioHeaderV10 h{}; h.length=static_cast<std::int32_t>(file_size);
    h.num_textures=3; h.num_skin_refs=2; h.num_skin_families=3;
    h.skin_index=static_cast<std::int32_t>(table); return h;
}
Buffer fixture() {
    Buffer b{}; put_i16(b,table,0); put_i16(b,table+2,1);
    put_i16(b,table+4,1); put_i16(b,table+6,2);
    put_i16(b,table+8,2); put_i16(b,table+10,0); return b;
}
bool reads_family_table() {
    const auto b=fixture(); const auto r=read_studio_skin_families_v10(b,header());
    return r && r.texture_indices.size()==6 && r.family(0).size()==2
        && r.family(0)[0]==0 && r.family(0)[1]==1
        && r.family(1)[0]==1 && r.family(1)[1]==2
        && r.family(2)[0]==2 && r.family(2)[1]==0;
}
bool rejects_invalid_texture_slot() {
    auto b=fixture(); put_i16(b,table+4,3);
    const auto r=read_studio_skin_families_v10(b,header());
    return !r && r.error==SkinFamilyReadError::InvalidTextureReference
        && r.texture_indices.empty();
}
bool rejects_negative_texture_slot() {
    auto b=fixture(); put_i16(b,table,-1);
    const auto r=read_studio_skin_families_v10(b,header());
    return !r && r.error==SkinFamilyReadError::InvalidTextureReference;
}
bool rejects_truncated_table() {
    auto h=header(); h.length=static_cast<std::int32_t>(table+10);
    const auto b=fixture(); const auto r=read_studio_skin_families_v10(b,h);
    return !r && r.error==SkinFamilyReadError::InvalidRange;
}
bool rejects_offset_before_header() {
    auto h=header(); h.skin_index=100;
    const auto b=fixture(); const auto r=read_studio_skin_families_v10(b,h);
    return !r && r.error==SkinFamilyReadError::InvalidOffset;
}
bool accepts_empty_table() {
    auto h=header(); h.length=244; h.num_skin_refs=0; h.num_skin_families=0; h.skin_index=0;
    const std::array<std::byte,244> b{};
    const auto r=read_studio_skin_families_v10(b,h);
    return r && r.texture_indices.empty() && r.family(0).empty();
}
}
int main() {
    return reads_family_table() && rejects_invalid_texture_slot()
        && rejects_negative_texture_slot() && rejects_truncated_table()
        && rejects_offset_before_header() && accepts_empty_table() ? 0 : 1;
}
