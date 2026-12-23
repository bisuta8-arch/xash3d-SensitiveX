#include "model/body_part_reader.hpp"

#include "foundation/byte_reader.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>

namespace sx::model {
namespace {

const SectionRange* find_body_part_range(const SectionDirectory& directory) noexcept {
    for (std::size_t i = 0; i < directory.section_count; ++i) {
        if (directory.sections[i].kind == SectionKind::BodyParts) {
            return &directory.sections[i];
        }
    }
    return nullptr;
}

} // namespace

BodyPartReadResult read_studio_body_parts_v10(
    std::span<const std::byte> file_data,
    const StudioHeaderV10& header,
    const SectionDirectory& directory)
{
    BodyPartReadResult result{};

    if (!directory.has_value()
        || directory.section_count > directory.sections.size()) {
        result.error = BodyPartReadError::InvalidDirectory;
        return result;
    }

    if (header.length < static_cast<std::int32_t>(kStudioHeaderV10Size)
        || static_cast<std::size_t>(header.length) > file_data.size()) {
        result.error = BodyPartReadError::FileTooSmall;
        return result;
    }

    if (header.num_body_parts < 0) {
        result.error = BodyPartReadError::InvalidModelCount;
        return result;
    }

    const SectionRange* range = find_body_part_range(directory);

    if (header.num_body_parts == 0) {
        if (range != nullptr && range->count != 0) {
            result.error = BodyPartReadError::InvalidDirectory;
        }
        return result;
    }

    if (range == nullptr) {
        result.error = BodyPartReadError::MissingBodyPartSection;
        return result;
    }

    const auto expected_count = static_cast<std::uint64_t>(header.num_body_parts);
    if (range->count != expected_count
        || range->size != expected_count * kStudioBodyPartV10Size
        || range->offset < kStudioHeaderV10Size
        || range->offset > static_cast<std::uint64_t>(header.length)
        || range->size > static_cast<std::uint64_t>(header.length) - range->offset
        || range->offset > file_data.size()
        || range->size > file_data.size() - static_cast<std::size_t>(range->offset)) {
        result.error = BodyPartReadError::InvalidDirectory;
        return result;
    }

    try {
        result.body_parts.reserve(static_cast<std::size_t>(header.num_body_parts));
    } catch (const std::bad_alloc&) {
        result.error = BodyPartReadError::AllocationFailure;
        return result;
    }

    const auto section_bytes = file_data.subspan(
        static_cast<std::size_t>(range->offset),
        static_cast<std::size_t>(range->size));
    sx::foundation::ByteReader reader{section_bytes};

    for (std::int32_t i = 0; i < header.num_body_parts; ++i) {
        StudioBodyPartV10 body_part{};

        const auto name = reader.read_bytes(kStudioBodyPartNameSize);
        const auto num_models = reader.read_i32_le();
        const auto base = reader.read_i32_le();
        const auto model_index = reader.read_i32_le();

        if (!name || !num_models || !base || !model_index) {
            result.error = BodyPartReadError::TruncatedRecord;
            result.body_parts.clear();
            return result;
        }

        for (std::size_t n = 0; n < body_part.name.size(); ++n) {
            body_part.name[n] = static_cast<char>(
                std::to_integer<unsigned char>(name.value[n]));
        }

        body_part.num_models = num_models.value;
        body_part.base = base.value;
        body_part.model_index = model_index.value;

        if (body_part.num_models < 0) {
            result.error = BodyPartReadError::InvalidModelCount;
            result.body_parts.clear();
            return result;
        }

        if (body_part.num_models > 0) {
            if (body_part.model_index < static_cast<std::int32_t>(kStudioHeaderV10Size)) {
                result.error = BodyPartReadError::InvalidSubModelOffset;
                result.body_parts.clear();
                return result;
            }

            const auto model_count = static_cast<std::uint64_t>(body_part.num_models);
            if (model_count > std::numeric_limits<std::uint64_t>::max()
                    / kStudioSubModelV10Size) {
                result.error = BodyPartReadError::InvalidSubModelRange;
                result.body_parts.clear();
                return result;
            }

            const auto model_bytes = model_count * kStudioSubModelV10Size;
            const auto model_offset = static_cast<std::uint64_t>(body_part.model_index);
            const auto declared_length = static_cast<std::uint64_t>(header.length);

            if (model_offset > declared_length
                || model_bytes > declared_length - model_offset
                || model_offset > file_data.size()
                || model_bytes > file_data.size() - static_cast<std::size_t>(model_offset)) {
                result.error = BodyPartReadError::InvalidSubModelRange;
                result.body_parts.clear();
                return result;
            }
        }

        try {
            result.body_parts.push_back(body_part);
        } catch (const std::bad_alloc&) {
            result.error = BodyPartReadError::AllocationFailure;
            result.body_parts.clear();
            return result;
        }
    }

    return result;
}

} // namespace sx::model
