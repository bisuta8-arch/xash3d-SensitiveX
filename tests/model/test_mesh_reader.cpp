#include "model/mesh_reader.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
namespace {
using namespace sx::model;
constexpr std::size_t mesh_offset = 244;
constexpr std::size_t tri_offset = mesh_offset + 20;
constexpr std::size_t file_size = tri_offset + 2;
using Buffer = std::array<std::byte, file_size>;
void put_i32(Buffer& b, std::size_t at, std::int32_t value) {
    const auto v = static_cast<std::uint32_t>(value);
    for (std::size_t i=0;i<4;++i) b[at+i]=static_cast<std::byte>((v>>(i*8))&0xffU);
}
struct Fixture { Buffer bytes{}; StudioSubModelV10 model{}; };
Fixture make_fixture() {
    Fixture f{}; f.model.num_meshes=1; f.model.mesh_index=mesh_offset; f.model.num_normals=3;
    put_i32(f.bytes,mesh_offset,1); put_i32(f.bytes,mesh_offset+4,tri_offset);
    put_i32(f.bytes,mesh_offset+8,0); put_i32(f.bytes,mesh_offset+12,3);
    put_i32(f.bytes,mesh_offset+16,0); return f;
}
bool reads_mesh() {
    const auto f=make_fixture();
    const auto r=read_studio_meshes_v10(f.bytes,file_size,1,{&f.model,1});
    return r && r.meshes.size()==1 && r.meshes[0].num_triangles==1
        && r.meshes[0].triangle_index==tri_offset && r.meshes[0].skin_reference==0
        && r.meshes[0].num_normals==3;
}
bool rejects_negative_count() {
    auto f=make_fixture(); put_i32(f.bytes,mesh_offset,-1);
    const auto r=read_studio_meshes_v10(f.bytes,file_size,1,{&f.model,1});
    return !r && r.error==MeshReadError::InvalidCount;
}
bool rejects_skin_reference() {
    auto f=make_fixture(); put_i32(f.bytes,mesh_offset+8,1);
    const auto r=read_studio_meshes_v10(f.bytes,file_size,1,{&f.model,1});
    return !r && r.error==MeshReadError::InvalidSkinReference;
}
bool rejects_triangle_offset() {
    auto f=make_fixture(); put_i32(f.bytes,mesh_offset+4,file_size-1);
    const auto r=read_studio_meshes_v10(f.bytes,file_size,1,{&f.model,1});
    return !r && r.error==MeshReadError::InvalidTriangleOffset;
}
bool rejects_mesh_range() {
    auto f=make_fixture(); f.model.mesh_index=file_size-4;
    const auto r=read_studio_meshes_v10(f.bytes,file_size,1,{&f.model,1});
    return !r && r.error==MeshReadError::InvalidMeshRange;
}
bool accepts_empty_list() {
    const std::array<std::byte,244> bytes{}; const std::array<StudioSubModelV10,1> models{};
    const auto r=read_studio_meshes_v10(bytes,244,0,models); return r && r.meshes.empty();
}
}
int main() {
    return reads_mesh() && rejects_negative_count() && rejects_skin_reference()
        && rejects_triangle_offset() && rejects_mesh_range() && accepts_empty_list() ? 0 : 1;
}
