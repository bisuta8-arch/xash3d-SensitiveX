#pragma once
#include "model/section_directory.hpp"
#include "model/studio_bone.hpp"
#include <cstddef>
#include <span>
#include <vector>
namespace sx::model {
enum class SectionReadError : std::uint8_t {
 None = 0, MissingBoneSection, InvalidDirectory, FileTooSmall, TruncatedRecord,
 InvalidBoneParent, InvalidBoneController, AllocationFailure
};
struct StudioBoneReadResult {
 std::vector<StudioBoneV10> bones{};
 SectionReadError error{SectionReadError::None};
 [[nodiscard]] bool has_value() const noexcept { return error == SectionReadError::None; }
 [[nodiscard]] explicit operator bool() const noexcept { return has_value(); }
};
// Decodes the validated bone range. Input bytes are borrowed and never modified.
[[nodiscard]] StudioBoneReadResult read_studio_bones_v10(
 std::span<const std::byte> file_data,
 const StudioHeaderV10& header,
 const SectionDirectory& directory);
} // namespace sx::model
