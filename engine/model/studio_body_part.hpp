#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace sx::model {

inline constexpr std::size_t kStudioBodyPartNameSize = 64;
inline constexpr std::uint64_t kStudioBodyPartV10Size = 76;
inline constexpr std::uint64_t kStudioSubModelV10Size = 112;

struct StudioBodyPartV10 {
    std::array<char, kStudioBodyPartNameSize> name{};
    std::int32_t num_models{};
    std::int32_t base{};
    std::int32_t model_index{};
};

} // namespace sx::model
