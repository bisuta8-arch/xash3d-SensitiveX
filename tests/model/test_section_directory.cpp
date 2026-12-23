#include "model/section_directory.hpp"
#include <cstdint>
#include <limits>
namespace {
using namespace sx::model;
StudioHeaderV10 base() { StudioHeaderV10 h{}; h.length=4096; return h; }
bool empty() { auto r=build_section_directory(base()); return r && r.section_count==0; }
bool fixed_arrays() {
 auto h=base(); h.num_bones=2; h.bone_index=244; h.num_textures=1; h.texture_index=468;
 auto r=build_section_directory(h);
 return r && r.section_count==2 && r.sections[0].kind==SectionKind::Bones && r.sections[0].size==224
  && r.sections[1].kind==SectionKind::Textures && r.sections[1].size==80;
}
bool skin_table() {
 auto h=base(); h.num_skin_refs=4; h.num_skin_families=3; h.skin_index=244;
 auto r=build_section_directory(h);
 return r && r.section_count==1 && r.sections[0].kind==SectionKind::SkinTable
  && r.sections[0].count==12 && r.sections[0].size==24;
}
bool transition_matrix() {
 auto h=base(); h.num_transitions=5; h.transition_index=244;
 auto r=build_section_directory(h);
 return r && r.section_count==1 && r.sections[0].kind==SectionKind::Transitions && r.sections[0].size==25;
}
bool truncated_records() {
 auto h=base(); h.length=300; h.num_bones=1; h.bone_index=244;
 auto r=build_section_directory(h); return !r && r.error==SectionDirectoryError::InvalidSectionRange;
}
bool header_overlap() {
 auto h=base(); h.num_textures=1; h.texture_index=100;
 auto r=build_section_directory(h); return !r && r.error==SectionDirectoryError::InvalidSectionRange;
}
bool negative_empty_offset() {
 auto h=base(); h.bone_index=-1;
 auto r=build_section_directory(h); return !r && r.error==SectionDirectoryError::NegativeCountOrOffset;
}
bool bad_length() {
 auto h=base(); h.length=100;
 auto r=build_section_directory(h); return !r && r.error==SectionDirectoryError::InvalidHeaderLength;
}
bool huge_skin_table() {
 auto h=base(); h.num_skin_refs=std::numeric_limits<std::int32_t>::max();
 h.num_skin_families=std::numeric_limits<std::int32_t>::max(); h.skin_index=244;
 auto r=build_section_directory(h); return !r && r.error==SectionDirectoryError::InvalidSectionRange;
}
}
int main() {
 return empty() && fixed_arrays() && skin_table() && transition_matrix() && truncated_records()
  && header_overlap() && negative_empty_offset() && bad_length() && huge_skin_table() ? 0 : 1;
}
