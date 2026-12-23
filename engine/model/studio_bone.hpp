#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace sx::model {
inline constexpr std::uint64_t kStudioBoneV10Size = 112;
inline constexpr std::size_t kStudioBoneNameSize = 32;
struct StudioBoneV10 {
 std::array<char,kStudioBoneNameSize> name{};
 std::int32_t parent{-1};
 std::int32_t unused{};
 std::array<std::int32_t,6> bone_controller{};
 std::array<float,6> value{};
 std::array<float,6> scale{};
};
} // namespace sx::model
