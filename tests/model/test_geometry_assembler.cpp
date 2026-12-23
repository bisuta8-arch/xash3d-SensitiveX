#include "model/geometry_assembler.hpp"
#include <array>
#include <cstdint>
namespace {
using namespace sx::model;
std::array<StudioVertexV10,4> vertices(){return {{{0,{0,0,0}},{1,{1,0,0}},{2,{1,1,0}},{3,{0,1,0}}}};}
std::array<StudioNormalV10,4> normals(){return {{{0,{0,0,1}},{1,{0,0,1}},{2,{0,0,1}},{3,{0,0,1}}}};}
StudioTriangleVertexV10 tv(std::int16_t i){return {i,i,static_cast<std::int16_t>(i*10),static_cast<std::int16_t>(i*20)};}
TriangleCommandReadResult strip(){TriangleCommandReadResult r{};r.triangle_count=2;TriangleCommandGroupV10 g{};g.type=TriangleGroupType::Strip;g.vertices={tv(0),tv(1),tv(2),tv(3)};r.groups.push_back(g);return r;}
TriangleCommandReadResult strip_with_normal_base(std::int16_t base){auto r=strip();for(std::size_t i=0;i<r.groups[0].vertices.size();++i)r.groups[0].vertices[i].normal_index=static_cast<std::int16_t>(base+static_cast<std::int16_t>(i));return r;}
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
bool normal_indices_are_global(){const auto v=vertices();std::array<StudioNormalV10,8> all{};for(std::size_t i=0;i<all.size();++i)all[i]={static_cast<std::uint8_t>(i),{static_cast<float>(i),0,1}};const std::array<StudioMeshV10,1> m{{{2,0,0,4,4}}};const std::array<TriangleCommandReadResult,1> c{{strip_with_normal_base(4)}};const auto r=assemble_studio_geometry_v10(m,v,all,c);
 return r&&r.triangles.size()==2&&r.triangles[0].vertices[0].normal.x==4.0f&&r.triangles[0].vertices[1].normal.x==5.0f&&r.triangles[0].vertices[2].normal.x==6.0f&&r.triangles[1].vertices[2].normal.x==7.0f;}
bool accepts_empty(){const std::array<StudioMeshV10,0> m{};const std::array<StudioVertexV10,0> v{};const std::array<StudioNormalV10,0> n{};const std::array<TriangleCommandReadResult,0> c{};const auto r=assemble_studio_geometry_v10(m,v,n,c);return r&&r.triangles.empty();}
}
int main(){return strip_winding()&&fan_topology()&&preserves_uv_and_bones()&&rejects_mesh_count()&&rejects_triangle_count()&&rejects_vertex_index()&&rejects_normal_index()&&normal_indices_are_global()&&accepts_empty()?0:1;}
