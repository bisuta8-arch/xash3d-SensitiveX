#include "model/geometry_assembler.hpp"
#include <array>
#include <cstdint>
namespace {
using namespace sx::model;
std::array<StudioVertexV10,4> vertices(){return {{{0,{0,0,0}},{1,{1,0,0}},{2,{1,1,0}},{3,{0,1,0}}}};}
std::array<StudioNormalV10,4> normals(){return {{{0,{0,0,1}},{1,{0,0,1}},{2,{0,0,1}},{3,{0,0,1}}}};}
StudioTriangleVertexV10 tv(std::int16_t i){return {i,i,static_cast<std::int16_t>(i*10),static_cast<std::int16_t>(i*20)};}
TriangleCommandReadResult strip(){TriangleCommandReadResult r{};r.triangle_count=2;TriangleCommandGroupV10 g{};g.type=TriangleGroupType::Strip;g.vertices={tv(0),tv(1),tv(2),tv(3)};r.groups.push_back(g);return r;}
TriangleCommandReadResult fan(){TriangleCommandReadResult r{};r.triangle_count=2;TriangleCommandGroupV10 g{};g.type=TriangleGroupType::Fan;g.vertices={tv(0),tv(1),tv(2),tv(3)};r.groups.push_back(g);return r;}
bool strip_winding(){const auto v=vertices();const auto n=normals();const std::array<StudioMeshV10,1> m{{{2,0,0,4,0}}};const std::array<TriangleCommandReadResult,1> c{{strip()}};const auto r=assemble_studio_geometry_v10(m,v,n,c);
 return r&&r.triangles.size()==2&&r.triangles[0].vertices[0].position.x==0&&r.triangles[0].vertices[1].position.x==1&&r.triangles[0].vertices[2].position.y==1&&r.triangles[1].vertices[0].position.y==1&&r.triangles[1].vertices[1].position.x==1&&r.triangles[1].vertices[2].position.x==0;}
bool fan_topology(){const auto v=vertices();const auto n=normals();const std::array<StudioMeshV10,1> m{{{2,0,0,4,0}}};const std::array<TriangleCommandReadResult,1> c{{fan()}};const auto r=assemble_studio_geometry_v10(m,v,n,c);
 return r&&r.triangles.size()==2&&r.triangles[0].vertices[0].position.x==0&&r.triangles[1].vertices[0].position.x==0&&r.triangles[1].vertices[1].position.y==1&&r.triangles[1].vertices[2].position.x==0;}
bool preserves_uv_and_bones(){const auto v=vertices();const auto n=normals();const std::array<StudioMeshV10,1> m{{{2,0,0,4,0}}};const std::array<TriangleCommandReadResult,1> c{{strip()}};const auto r=assemble_studio_geometry_v10(m,v,n,c);
 return r&&r.triangles[0].vertices[1].s==10&&r.triangles[0].vertices[1].t==20&&r.triangles[0].vertices[1].vertex_bone_index==1&&r.triangles[0].vertices[1].normal_bone_index==1;}
bool rejects_mesh_count(){const auto v=vertices();const auto n=normals();const std::array<StudioMeshV10,1> m{{{2,0,0,4,0}}};const std::array<TriangleCommandReadResult,0> c{};const auto r=assemble_studio_geometry_v10(m,v,n,c);return !r&&r.error==GeometryAssemblyError::MeshCommandCountMismatch;}
bool rejects_triangle_count(){const auto v=vertices();const auto n=normals();const std::array<StudioMeshV10,1> m{{{1,0,0,4,0}}};const std::array<TriangleCommandReadResult,1> c{{strip()}};const auto r=assemble_studio_geometry_v10(m,v,n,c);return !r&&r.error==GeometryAssemblyError::TriangleCountMismatch;}
bool rejects_vertex_index(){const auto v=vertices();const auto n=normals();auto x=strip();x.groups[0].vertices[0].vertex_index=9;const std::array<StudioMeshV10,1> m{{{2,0,0,4,0}}};const std::array<TriangleCommandReadResult,1> c{{x}};const auto r=assemble_studio_geometry_v10(m,v,n,c);return !r&&r.error==GeometryAssemblyError::InvalidVertexIndex;}
bool rejects_normal_index(){const auto v=vertices();const auto n=normals();auto x=strip();x.groups[0].vertices[0].normal_index=9;const std::array<StudioMeshV10,1> m{{{2,0,0,4,0}}};const std::array<TriangleCommandReadResult,1> c{{x}};const auto r=assemble_studio_geometry_v10(m,v,n,c);return !r&&r.error==GeometryAssemblyError::InvalidNormalIndex;}
bool normal_index_offset(){const auto v=vertices();auto n=normals();n[0].direction={-1,0,0};n[1].direction={-2,0,0};n[2].direction={-3,0,0};n[3].direction={-4,0,0};n[0].bone_index=0;n[1].bone_index=0;n[2].bone_index=0;n[3].bone_index=0;std::array<StudioNormalV10,8> all{};for(std::size_t i=0;i<4;++i){all[i]=n[i];all[i+4]=n[i];}const std::array<StudioMeshV10,1> m{{{2,0,0,4,4}}};const std::array<TriangleCommandReadResult,1> c{{strip()}};const auto r=assemble_studio_geometry_v10(m,v,all,c);return r&&r.triangles.size()==2&&r.triangles[0].vertices[0].normal.x==-1&&r.triangles[0].vertices[1].normal.x==-2&&r.triangles[0].vertices[2].normal.x==-3;}
bool accepts_empty(){const std::array<StudioMeshV10,0> m{};const std::array<StudioVertexV10,0> v{};const std::array<StudioNormalV10,0> n{};const std::array<TriangleCommandReadResult,0> c{};const auto r=assemble_studio_geometry_v10(m,v,n,c);return r&&r.triangles.empty();}
}
int main(){return strip_winding()&&fan_topology()&&preserves_uv_and_bones()&&rejects_mesh_count()&&rejects_triangle_count()&&rejects_vertex_index()&&rejects_normal_index()&&normal_index_offset()&&accepts_empty()?0:1;}
