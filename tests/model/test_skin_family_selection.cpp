#include "model/skin_family_selection.hpp"

#include <cstdint>
#include <vector>

namespace
{
using namespace sx::model;

SkinFamilyReadResult make_families()
{
    SkinFamilyReadResult result{};
    result.skin_reference_count = 2;
    result.family_count = 3;
    result.texture_indices = {0, 1, 1, 2, 2, 0};
    return result;
}

bool starts_with_first_family()
{
    const auto families = make_families();
    SkinFamilySelection selection;
    return selection.selected_family() == 0
        && selection.texture_slot(families, 0) == 0
        && selection.texture_slot(families, 1) == 1;
}

bool selects_other_family()
{
    const auto families = make_families();
    SkinFamilySelection selection;
    return selection.select(families, 1)
        && selection.selected_family() == 1
        && selection.texture_slot(families, 0) == 1
        && selection.texture_slot(families, 1) == 2;
}

bool rejects_invalid_family_without_changing_selection()
{
    const auto families = make_families();
    SkinFamilySelection selection;
    return !selection.select(families, 3)
        && selection.selected_family() == 0;
}

bool rejects_invalid_skin_reference()
{
    const auto families = make_families();
    SkinFamilySelection selection;
    return !selection.texture_slot(families, 2).has_value();
}

bool rejects_invalid_table()
{
    auto families = make_families();
    families.error = SkinFamilyReadError::InvalidRange;
    SkinFamilySelection selection;
    return !selection.select(families, 1)
        && !selection.texture_slot(families, 0).has_value();
}
}

int main()
{
    return starts_with_first_family() && selects_other_family()
        && rejects_invalid_family_without_changing_selection()
        && rejects_invalid_skin_reference() && rejects_invalid_table() ? 0 : 1;
}
