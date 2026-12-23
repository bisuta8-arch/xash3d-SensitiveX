#include "model/section_reader.hpp"
#include "foundation/byte_reader.hpp"
#include <algorithm>
#include <new>
namespace sx::model {
StudioBoneReadResult read_studio_bones_v10(
 std::span<const std::byte> file_data,
 const StudioHeaderV10& header,
 const SectionDirectory& directory)
{
 StudioBoneReadResult result{};
 if (!directory || directory.section_count > directory.sections.size()
  || header.num_bones < 0 || header.num_bone_controllers < 0) {
  result.error=SectionReadError::InvalidDirectory; return result;
 }
 if (header.length < static_cast<std::int32_t>(kStudioHeaderV10Size)
  || static_cast<std::size_t>(header.length) > file_data.size()) {
  result.error=SectionReadError::FileTooSmall; return result;
 }
 const SectionRange* bone_range=nullptr;
 for (std::size_t i=0;i<directory.section_count;++i) {
  if (directory.sections[i].kind==SectionKind::Bones) { bone_range=&directory.sections[i]; break; }
 }
 if (header.num_bones==0) {
  if (bone_range!=nullptr && bone_range->count!=0) result.error=SectionReadError::InvalidDirectory;
  return result;
 }
 if (bone_range==nullptr) { result.error=SectionReadError::MissingBoneSection; return result; }
 if (bone_range->count!=static_cast<std::uint64_t>(header.num_bones)
  || bone_range->count > UINT64_MAX/kStudioBoneV10Size
  || bone_range->size!=bone_range->count*kStudioBoneV10Size
  || bone_range->offset>file_data.size()
  || bone_range->size>file_data.size()-static_cast<std::size_t>(bone_range->offset)) {
  result.error=SectionReadError::InvalidDirectory; return result;
 }
 try { result.bones.reserve(static_cast<std::size_t>(bone_range->count)); }
 catch (const std::bad_alloc&) { result.error=SectionReadError::AllocationFailure; return result; }
 sx::foundation::ByteReader reader{file_data};
 if (!reader.seek(static_cast<std::size_t>(bone_range->offset))) {
  result.error=SectionReadError::InvalidDirectory; return result;
 }
 for (std::uint64_t i=0;i<bone_range->count;++i) {
  StudioBoneV10 bone{};
  const auto name=reader.read_bytes(kStudioBoneNameSize);
  const auto parent=reader.read_i32_le();
  const auto unused=reader.read_i32_le();
  if (!name || !parent || !unused) { result.error=SectionReadError::TruncatedRecord; result.bones.clear(); return result; }
  for (std::size_t n=0;n<bone.name.size();++n)
   bone.name[n]=static_cast<char>(std::to_integer<unsigned char>(name.value[n]));
  bone.parent=parent.value; bone.unused=unused.value;
  for (auto& controller:bone.bone_controller) {
   const auto value=reader.read_i32_le();
   if (!value) { result.error=SectionReadError::TruncatedRecord; result.bones.clear(); return result; }
   controller=value.value;
  }
  for (auto& value:bone.value) {
   const auto field=reader.read_f32_le();
   if (!field) { result.error=SectionReadError::TruncatedRecord; result.bones.clear(); return result; }
   value=field.value;
  }
  for (auto& scale:bone.scale) {
   const auto field=reader.read_f32_le();
   if (!field) { result.error=SectionReadError::TruncatedRecord; result.bones.clear(); return result; }
   scale=field.value;
  }
  if (bone.parent < -1 || bone.parent >= header.num_bones || bone.parent == static_cast<std::int32_t>(i)) {
   result.error=SectionReadError::InvalidBoneParent; result.bones.clear(); return result;
  }
  for (const auto controller:bone.bone_controller) {
   if (controller < -1 || controller >= header.num_bone_controllers) {
    result.error=SectionReadError::InvalidBoneController; result.bones.clear(); return result;
   }
  }
  result.bones.push_back(bone);
 }
 return result;
}
} // namespace sx::model
