#include "model/vertex_reader.hpp"
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <iostream>
namespace {
using namespace sx::model;
constexpr std::size_t info_at=244, data_at=245, file_size=257;
using Buffer=std::array<std::byte,file_size>;
void put_u32(Buffer& b,std::size_t at,std::uint32_t v){for(std::size_t i=0;i<4;++i)b[at+i]=static_cast<std::byte>((v>>(i*8))&0xffU);}
void put_f32(Buffer& b,std::size_t at,float v){put_u32(b,at,std::bit_cast<std::uint32_t>(v));}
struct Fixture{Buffer bytes{};StudioSubModelV10 model{};};
Fixture make_fixture(){Fixture f{};f.model.num_vertices=1;f.model.vertex_info_index=info_at;f.model.vertex_index=data_at;
 f.bytes[info_at]=std::byte{0};put_f32(f.bytes,data_at,1.25f);put_f32(f.bytes,data_at+4,-2.0f);put_f32(f.bytes,data_at+8,3.5f);return f;}
bool reads_vertex(){const auto f=make_fixture();const auto r=read_studio_vertices_v10(f.bytes,file_size,1,f.model);
 return r&&r.vertices.size()==1&&r.vertices[0].bone_index==0&&r.vertices[0].position.x==1.25f
 &&r.vertices[0].position.y==-2.0f&&r.vertices[0].position.z==3.5f;}
bool rejects_bone(){auto f=make_fixture();f.bytes[info_at]=std::byte{1};const auto r=read_studio_vertices_v10(f.bytes,file_size,1,f.model);
 return !r&&r.error==GeometryReadError::InvalidBoneIndex;}
bool rejects_non_finite(){auto f=make_fixture();put_u32(f.bytes,data_at,0x7f800000U);
 const auto r=read_studio_vertices_v10(f.bytes,file_size,1,f.model);return !r&&r.error==GeometryReadError::NonFiniteCoordinate;}
bool rejects_range(){auto f=make_fixture();f.model.vertex_index=file_size-4;const auto r=read_studio_vertices_v10(f.bytes,file_size,1,f.model);
 return !r&&r.error==GeometryReadError::InvalidRange;}
bool accepts_empty(){const std::array<std::byte,244>b{};StudioSubModelV10 m{};const auto r=read_studio_vertices_v10(b,244,0,m);return r&&r.vertices.empty();}
}
int main(){bool ok=true;const auto check=[&](const char*n,bool v){if(!v){std::cerr<<"FAILED: "<<n<<'\n';ok=false;}};
 check("reads_vertex",reads_vertex());check("rejects_bone",rejects_bone());check("rejects_non_finite",rejects_non_finite());check("rejects_range",rejects_range());check("accepts_empty",accepts_empty());return ok?0:1;}
