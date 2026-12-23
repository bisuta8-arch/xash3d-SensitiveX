#include "model/studio_model_document.hpp"

#include "model/section_directory.hpp"
#include "model/texture_reader.hpp"
#include "palette/studio_texture_palette_session.hpp"

#include <new>
#include <stdexcept>
#include <utility>

namespace sx::model
{

struct StudioModelDocument::State
{
    std::vector<std::byte> source_bytes;
    StudioHeaderV10 header{};
    std::vector<StudioTextureV10> textures;
    SkinFamilyReadResult skin_families;
    SkinFamilySelection skin_family_selection;
    sx::palette::StudioTexturePaletteSession palette_session;
};

StudioModelDocument::StudioModelDocument() = default;
StudioModelDocument::~StudioModelDocument() = default;

StudioModelDocumentError StudioModelDocument::load(
    std::span<const std::byte> file_data)
{
    try
    {
        auto next = std::make_unique<State>();
        next->source_bytes.assign(file_data.begin(), file_data.end());

        const auto header_result = read_studio_header_v10(next->source_bytes);
        if (!header_result)
            return StudioModelDocumentError::HeaderReadFailed;

        next->header = header_result.header;

        const auto directory = build_section_directory(next->header);
        if (!directory)
            return StudioModelDocumentError::SectionDirectoryFailed;

        auto skin_result = read_studio_skin_families_v10(
            next->source_bytes, next->header);
        if (!skin_result)
        {
            return skin_result.error == SkinFamilyReadError::AllocationFailure
                ? StudioModelDocumentError::AllocationFailure
                : StudioModelDocumentError::SkinFamilyReadFailed;
        }
        next->skin_families = std::move(skin_result);

        auto texture_result = read_studio_textures_v10(
            next->source_bytes,
            next->header.length,
            next->header,
            directory);
        if (!texture_result)
            return StudioModelDocumentError::TextureReadFailed;

        next->textures = std::move(texture_result.textures);
        if (!next->palette_session.bind(next->textures))
            return StudioModelDocumentError::PaletteBindingFailed;

        state_ = std::move(next);
        return StudioModelDocumentError::None;
    }
    catch (const std::bad_alloc&)
    {
        return StudioModelDocumentError::AllocationFailure;
    }
    catch (const std::length_error&)
    {
        return StudioModelDocumentError::AllocationFailure;
    }
}

void StudioModelDocument::close() noexcept
{
    state_.reset();
}

bool StudioModelDocument::is_loaded() const noexcept
{
    return state_ != nullptr;
}

bool StudioModelDocument::is_dirty() const noexcept
{
    if (!state_)
        return false;

    for (std::size_t i = 0; i < state_->textures.size(); ++i)
    {
        if (state_->palette_session.is_modified(i))
            return true;
    }
    return false;
}

const StudioHeaderV10* StudioModelDocument::header() const noexcept
{
    return state_ ? &state_->header : nullptr;
}

const std::vector<StudioTextureV10>* StudioModelDocument::textures() const noexcept
{
    return state_ ? &state_->textures : nullptr;
}

const SkinFamilyReadResult* StudioModelDocument::skin_families() const noexcept
{
    return state_ ? &state_->skin_families : nullptr;
}

bool StudioModelDocument::select_skin_family(std::size_t family_index) noexcept
{
    return state_ && state_->skin_family_selection.select(
        state_->skin_families, family_index);
}

std::size_t StudioModelDocument::selected_skin_family() const noexcept
{
    return state_ ? state_->skin_family_selection.selected_family() : 0;
}

std::optional<std::uint16_t> StudioModelDocument::texture_slot_for_skin_reference(
    std::size_t skin_reference) const noexcept
{
    if (!state_)
        return std::nullopt;
    return state_->skin_family_selection.texture_slot(
        state_->skin_families, skin_reference);
}

std::span<const std::byte> StudioModelDocument::source_file_bytes() const noexcept
{
    return state_ ? std::span<const std::byte>{state_->source_bytes}
                  : std::span<const std::byte>{};
}

sx::palette::StudioTexturePaletteSession*
StudioModelDocument::palette_session() noexcept
{
    return state_ ? &state_->palette_session : nullptr;
}

} // namespace sx::model
