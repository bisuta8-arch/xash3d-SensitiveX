#include "model/skin_family_selection.hpp"

namespace sx::model
{

bool SkinFamilySelection::select(
    const SkinFamilyReadResult& families,
    std::size_t family_index) noexcept
{
    if (!families.has_value() || families.family_count < 0
        || family_index >= static_cast<std::size_t>(families.family_count))
        return false;

    selected_family_ = family_index;
    return true;
}

std::size_t SkinFamilySelection::selected_family() const noexcept
{
    return selected_family_;
}

std::optional<std::uint16_t> SkinFamilySelection::texture_slot(
    const SkinFamilyReadResult& families,
    std::size_t skin_reference) const noexcept
{
    if (!families.has_value() || families.family_count < 0
        || selected_family_ >= static_cast<std::size_t>(families.family_count)
        || families.skin_reference_count <= 0
        || skin_reference >= static_cast<std::size_t>(families.skin_reference_count))
        return std::nullopt;

    const auto selected = families.family(selected_family_);
    if (selected.size() != static_cast<std::size_t>(families.skin_reference_count)
        || skin_reference >= selected.size())
        return std::nullopt;

    return selected[skin_reference];
}

} // namespace sx::model
