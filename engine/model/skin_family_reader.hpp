#pragma once
#include "model/studio_header.hpp"
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
namespace sx::model {
enum class SkinFamilyReadError : std::uint8_t {
    None = 0, InvalidCounts, InvalidOffset, InvalidRange,
    InvalidTextureReference, AllocationFailure
};
struct SkinFamilyReadResult {
    std::vector<std::uint16_t> texture_indices{};
    std::int32_t skin_reference_count{};
    std::int32_t family_count{};
    SkinFamilyReadError error{SkinFamilyReadError::None};
    [[nodiscard]] bool has_value() const noexcept { return error == SkinFamilyReadError::None; }
    [[nodiscard]] explicit operator bool() const noexcept { return has_value(); }
    [[nodiscard]] std::span<const std::uint16_t> family(std::size_t index) const noexcept {
        if (index >= static_cast<std::size_t>(family_count) || skin_reference_count <= 0) return {};
        const auto first = index * static_cast<std::size_t>(skin_reference_count);
        return {texture_indices.data() + first, static_cast<std::size_t>(skin_reference_count)};
    }
};
// Reads the family-major int16 texture-slot table from the main MDL file.
[[nodiscard]] SkinFamilyReadResult read_studio_skin_families_v10(
    std::span<const std::byte> file_data, const StudioHeaderV10& header);
} // namespace sx::model
