#pragma once
#include "model/studio_header.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
namespace sx::model {
enum class SectionKind : std::uint8_t { Bones, BoneControllers, Hitboxes, Sequences, SequenceGroups, Textures, SkinTable, BodyParts, Attachments, Transitions };
struct SectionRange { SectionKind kind{}; std::uint64_t offset{}; std::uint64_t size{}; std::uint64_t count{}; };
inline constexpr std::size_t kTopLevelSectionCount = 10;
enum class SectionDirectoryError : std::uint8_t { None = 0, InvalidHeaderLength, NegativeCountOrOffset, ArithmeticOverflow, InvalidSectionRange };
struct SectionDirectory {
 std::array<SectionRange, kTopLevelSectionCount> sections{};
 std::size_t section_count{};
 SectionDirectoryError error{SectionDirectoryError::None};
 [[nodiscard]] constexpr bool has_value() const noexcept { return error == SectionDirectoryError::None; }
 [[nodiscard]] constexpr explicit operator bool() const noexcept { return has_value(); }
};
// Builds fixed-size top-level v10 record ranges. Does not decode records or reject overlaps.
[[nodiscard]] SectionDirectory build_section_directory(const StudioHeaderV10& header) noexcept;
} // namespace sx::model
