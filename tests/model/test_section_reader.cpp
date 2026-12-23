#include "model/section_reader.hpp"
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
namespace {
using namespace sx::model;
constexpr std::size_t kFileSize=244+112;
using Buffer=std::array<std::byte,kFileSize>;
void put_u32(Buffer& b,std::size_t p,std::uint32_t v) {
 for(std::size_t i=0;i<4;++i)b[p+i]=static_cast<std::byte>((v>>(i*8))&0xffU);
}
void put_i32(Buffer& b,std::size_t p,std::int32_t v){put_u32(b,p,static_cast<std::uint32_t>(v));}
void put_f32(Buffer& b,std::size_t p,float v){put_u32(b,p,std::bit_cast<std::uint32_t>(v));}
void put_name(Buffer& b,std::size_t p,const char* s){for(std::size_t i=0;s[i]&&i<32;++i)b[p+i]=static_cast<std::byte>(s[i]);}
struct Fixture { Buffer bytes{}; StudioHeaderV10 header{}; SectionDirectory directory{}; };
Fixture fixture() {
 Fixture f{}; f.header.length=static_cast<std::int32_t>(kFileSize); f.header.num_bones=1;
 f.header.bone_index=244; f.header.num_bone_controllers=1;
 f.directory.section_count=1;
 f.directory.sections[0]={SectionKind::Bones,244,112,1};
 put_name(f.bytes,244,"root"); put_i32(f.bytes,276,-1); put_i32(f.bytes,280,0);
 for(std::size_t i=0;i<6;++i)put_i32(f.bytes,284+i*4,-1);
 for(std::size_t i=0;i<6;++i)put_f32(f.bytes,308+i*4,static_cast<float>(i)+0.5f);
 for(std::size_t i=0;i<6;++i)put_f32(f.bytes,332+i*4,1.0f);
 return f;
}
bool valid_bone() {
 auto f=fixture(); auto r=read_studio_bones_v10(f.bytes,f.header,f.directory);
 return r && r.bones.size()==1 && r.bones[0].name[0]=='r' && r.bones[0].parent==-1
  && r.bones[0].bone_controller[5]==-1 && r.bones[0].value[3]==3.5f && r.bones[0].scale[0]==1.0f;
}
bool invalid_parent() {
 auto f=fixture(); put_i32(f.bytes,276,2);
 auto r=read_studio_bones_v10(f.bytes,f.header,f.directory);
 return !r && r.error==SectionReadError::InvalidBoneParent;
}
bool invalid_controller() {
 auto f=fixture(); put_i32(f.bytes,284,1);
 auto r=read_studio_bones_v10(f.bytes,f.header,f.directory);
 return !r && r.error==SectionReadError::InvalidBoneController;
}
bool rejects_short_file() {
 auto f=fixture();
 auto r=read_studio_bones_v10(std::span<const std::byte>{f.bytes.data(),f.bytes.size()-1},f.header,f.directory);
 return !r && r.error==SectionReadError::FileTooSmall;
}
bool rejects_bad_directory() {
 auto f=fixture(); f.directory.sections[0].size=111;
 auto r=read_studio_bones_v10(f.bytes,f.header,f.directory);
 return !r && r.error==SectionReadError::InvalidDirectory;
}
bool empty_bone_list() {
 auto f=fixture(); f.header.num_bones=0;
 auto r=read_studio_bones_v10(f.bytes,f.header,SectionDirectory{});
 return r && r.bones.empty();
}
}
int main(){return valid_bone()&&invalid_parent()&&invalid_controller()&&rejects_short_file()&&rejects_bad_directory()&&empty_bone_list()?0:1;}
