#pragma once

#include "model/studio_body_part.hpp"
#include "model/studio_sub_model.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace sx::model {

enum class SubModelReadError : std::uint8_t {
    None = 0,
    InvalidHeaderLength,
    FileTooSmall,
    InvalidBodyPart,
    InvalidSubModelOffset,
    InvalidSubModelRange,
    InvalidRecord,
    InvalidCount,
    InvalidArrayOffset,
    InvalidArrayRange,
    AllocationFailure
};

struct SubModelReadResult {
    std::vector<StudioSubModelV10> sub_models{};
    SubModelReadError error{SubModelReadError::None};

    [[nodiscard]] bool has_value() const noexcept {
        return error == SubModelReadError::None;
    }

    [[nodiscard]] explicit operator bool() const noexcept {
        return has_value();
    }
};

// Decodes mstudiomodel_t descriptors and validates their mesh/vertex/normal arrays.
// The returned array offsets remain file-relative; nested records are decoded later.
[[nodiscard]] SubModelReadResult read_studio_sub_models_v10(
    std::span<const std::byte> file_data,
    std::int32_t declared_file_length,
    std::span<const StudioBodyPartV10> body_parts);

} // namespace sx::model
