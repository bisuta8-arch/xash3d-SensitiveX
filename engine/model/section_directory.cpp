#include "model/section_directory.hpp"
#include <cstdint>
#include <limits>
namespace sx::model { namespace {
bool checked_multiply(std::uint64_t a, std::uint64_t b, std::uint64_t& out) noexcept {
 if (b != 0 && a > std::numeric_limits<std::uint64_t>::max() / b) return false;
 out = a * b; return true;
}
bool append(SectionDirectory& d, SectionKind kind, std::int32_t count, std::int32_t offset,
            std::uint64_t record_size, std::uint64_t length) noexcept {
 if (count < 0 || offset < 0) { d.error = SectionDirectoryError::NegativeCountOrOffset; return false; }
 if (count == 0) return true;
 std::uint64_t bytes{};
 if (!checked_multiply(static_cast<std::uint64_t>(count), record_size, bytes)) {
  d.error = SectionDirectoryError::ArithmeticOverflow; return false;
 }
 const auto start = static_cast<std::uint64_t>(offset);
 if (start < kStudioHeaderV10Size || start > length || bytes > length - start) {
  d.error = SectionDirectoryError::InvalidSectionRange; return false;
 }
 d.sections[d.section_count++] = SectionRange{kind, start, bytes, static_cast<std::uint64_t>(count)};
 return true;
}
} // namespace
SectionDirectory build_section_directory(const StudioHeaderV10& h) noexcept {
 SectionDirectory d{};
 if (h.length < static_cast<std::int32_t>(kStudioHeaderV10Size)) {
  d.error = SectionDirectoryError::InvalidHeaderLength; return d;
 }
 constexpr std::uint64_t bone=112, controller=24, hitbox=32, sequence=176,
                         sequence_group=104, texture=80, bodypart=76, attachment=88;
 const auto length=static_cast<std::uint64_t>(h.length);
 if (!append(d,SectionKind::Bones,h.num_bones,h.bone_index,bone,length)
  || !append(d,SectionKind::BoneControllers,h.num_bone_controllers,h.bone_controller_index,controller,length)
  || !append(d,SectionKind::Hitboxes,h.num_hitboxes,h.hitbox_index,hitbox,length)
  || !append(d,SectionKind::Sequences,h.num_sequences,h.sequence_index,sequence,length)
  || !append(d,SectionKind::SequenceGroups,h.num_sequence_groups,h.sequence_group_index,sequence_group,length)
  || !append(d,SectionKind::Textures,h.num_textures,h.texture_index,texture,length)) return d;
 if (h.num_skin_refs<0 || h.num_skin_families<0 || h.skin_index<0) {
  d.error=SectionDirectoryError::NegativeCountOrOffset; return d;
 }
 std::uint64_t skin_entries{}, skin_bytes{};
 if (!checked_multiply(static_cast<std::uint64_t>(h.num_skin_refs),static_cast<std::uint64_t>(h.num_skin_families),skin_entries)
  || !checked_multiply(skin_entries,sizeof(std::int16_t),skin_bytes)) {
  d.error=SectionDirectoryError::ArithmeticOverflow; return d;
 }
 if (skin_entries!=0) {
  const auto start=static_cast<std::uint64_t>(h.skin_index);
  if (start<kStudioHeaderV10Size || start>length || skin_bytes>length-start) {
   d.error=SectionDirectoryError::InvalidSectionRange; return d;
  }
  d.sections[d.section_count++]=SectionRange{SectionKind::SkinTable,start,skin_bytes,skin_entries};
 }
 if (!append(d,SectionKind::BodyParts,h.num_body_parts,h.body_part_index,bodypart,length)
  || !append(d,SectionKind::Attachments,h.num_attachments,h.attachment_index,attachment,length)) return d;
 if (h.num_transitions<0 || h.transition_index<0) {
  d.error=SectionDirectoryError::NegativeCountOrOffset; return d;
 }
 std::uint64_t transition_bytes{};
 if (!checked_multiply(static_cast<std::uint64_t>(h.num_transitions),static_cast<std::uint64_t>(h.num_transitions),transition_bytes)) {
  d.error=SectionDirectoryError::ArithmeticOverflow; return d;
 }
 if (transition_bytes!=0) {
  const auto start=static_cast<std::uint64_t>(h.transition_index);
  if (start<kStudioHeaderV10Size || start>length || transition_bytes>length-start) {
   d.error=SectionDirectoryError::InvalidSectionRange; return d;
  }
  d.sections[d.section_count++]=SectionRange{SectionKind::Transitions,start,transition_bytes,static_cast<std::uint64_t>(h.num_transitions)};
 }
 return d;
}
} // namespace sx::model
