#include "model/skin_family_reader.hpp"
#include "foundation/byte_reader.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <stdexcept>
namespace sx::model {
SkinFamilyReadResult read_studio_skin_families_v10(
    std::span<const std::byte> file_data, const StudioHeaderV10& header) {
    SkinFamilyReadResult result{};
    result.skin_reference_count = header.num_skin_refs;
    result.family_count = header.num_skin_families;
    if (header.length < static_cast<std::int32_t>(kStudioHeaderV10Size)
        || static_cast<std::size_t>(header.length) > file_data.size()
        || header.num_skin_refs < 0 || header.num_skin_families < 0
        || header.num_textures < 0) {
        result.error = SkinFamilyReadError::InvalidCounts;
        return result;
    }
    if (header.num_skin_refs == 0 || header.num_skin_families == 0)
        return result;
    if (header.num_textures == 0 || header.skin_index < static_cast<std::int32_t>(kStudioHeaderV10Size)) {
        result.error = SkinFamilyReadError::InvalidOffset;
        return result;
    }
    const auto refs = static_cast<std::uint64_t>(header.num_skin_refs);
    const auto families = static_cast<std::uint64_t>(header.num_skin_families);
    if (families > std::numeric_limits<std::uint64_t>::max() / refs) {
        result.error = SkinFamilyReadError::InvalidRange;
        return result;
    }
    const auto entries = refs * families;
    if (entries > std::numeric_limits<std::uint64_t>::max() / sizeof(std::int16_t)) {
        result.error = SkinFamilyReadError::InvalidRange;
        return result;
    }
    const auto byte_count = entries * sizeof(std::int16_t);
    const auto offset = static_cast<std::uint64_t>(header.skin_index);
    const auto length = static_cast<std::uint64_t>(header.length);
    if (offset > length || byte_count > length - offset
        || entries > std::numeric_limits<std::size_t>::max()) {
        result.error = SkinFamilyReadError::InvalidRange;
        return result;
    }
    try {
        if (entries > result.texture_indices.max_size()) {
            result.error = SkinFamilyReadError::AllocationFailure;
            return result;
        }
        result.texture_indices.reserve(static_cast<std::size_t>(entries));
    } catch (const std::bad_alloc&) {
        result.error = SkinFamilyReadError::AllocationFailure;
        return result;
    } catch (const std::length_error&) {
        result.error = SkinFamilyReadError::AllocationFailure;
        return result;
    }
    sx::foundation::ByteReader reader{file_data.subspan(
        static_cast<std::size_t>(offset), static_cast<std::size_t>(byte_count))};
    for (std::uint64_t i = 0; i < entries; ++i) {
        const auto texture = reader.read_i16_le();
        if (!texture) {
            result.error = SkinFamilyReadError::InvalidRange;
            result.texture_indices.clear();
            return result;
        }
        if (texture.value < 0 || texture.value >= header.num_textures) {
            result.error = SkinFamilyReadError::InvalidTextureReference;
            result.texture_indices.clear();
            return result;
        }
        try {
            result.texture_indices.push_back(static_cast<std::uint16_t>(texture.value));
        } catch (const std::bad_alloc&) {
            result.error = SkinFamilyReadError::AllocationFailure;
            result.texture_indices.clear();
            return result;
        } catch (const std::length_error&) {
            result.error = SkinFamilyReadError::AllocationFailure;
            result.texture_indices.clear();
            return result;
        }
    }
    return result;
}
} // namespace sx::model
