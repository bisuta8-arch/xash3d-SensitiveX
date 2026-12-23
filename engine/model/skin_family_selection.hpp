#pragma once

#include "model/skin_family_reader.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace sx::model {

// Holds the active skin-family index and resolves mesh skin references to texture slots.
class SkinFamilySelection
{
public:
    [[nodiscard]] bool select(const SkinFamilyReadResult& families,
                              std::size_t family_index) noexcept;

    [[nodiscard]] std::size_t selected_family() const noexcept;

    [[nodiscard]] std::optional<std::uint16_t> texture_slot(
        const SkinFamilyReadResult& families,
        std::size_t skin_reference) const noexcept;

private:
    std::size_t selected_family_{};
};

} // namespace sx::model
