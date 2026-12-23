#pragma once

#include "model/section_directory.hpp"
#include "model/studio_body_part.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace sx::model {

enum class BodyPartReadError : std::uint8_t {
    None = 0,
    MissingBodyPartSection,
    InvalidDirectory,
    FileTooSmall,
    TruncatedRecord,
    InvalidModelCount,
    InvalidSubModelOffset,
    InvalidSubModelRange,
    AllocationFailure
};

struct BodyPartReadResult {
    std::vector<StudioBodyPartV10> body_parts{};
    BodyPartReadError error{BodyPartReadError::None};

    [[nodiscard]] bool has_value() const noexcept {
        return error == BodyPartReadError::None;
    }

    [[nodiscard]] explicit operator bool() const noexcept {
        return has_value();
    }
};

// Decodes body-part descriptors and validates each nested submodel record range.
// Submodel records themselves are decoded by a later reader.
[[nodiscard]] BodyPartReadResult read_studio_body_parts_v10(
    std::span<const std::byte> file_data,
    const StudioHeaderV10& header,
    const SectionDirectory& directory);

} // namespace sx::model
