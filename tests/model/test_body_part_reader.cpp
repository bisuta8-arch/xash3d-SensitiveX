#include "model/body_part_reader.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace {

using namespace sx::model;

constexpr std::size_t kBodyPartOffset = 244;
constexpr std::size_t kSubModelOffset = kBodyPartOffset + 76;
constexpr std::size_t kFileSize = kSubModelOffset + 112;
using Buffer = std::array<std::byte, kFileSize>;

void put_u32(Buffer& bytes, std::size_t offset, std::uint32_t value) {
    for (std::size_t i = 0; i < 4; ++i) {
        bytes[offset + i] = static_cast<std::byte>((value >> (i * 8)) & 0xffU);
    }
}

void put_i32(Buffer& bytes, std::size_t offset, std::int32_t value) {
    put_u32(bytes, offset, static_cast<std::uint32_t>(value));
}

void put_name(Buffer& bytes, std::size_t offset, const char* name) {
    for (std::size_t i = 0; name[i] != '\0' && i < kStudioBodyPartNameSize; ++i) {
        bytes[offset + i] = static_cast<std::byte>(name[i]);
    }
}

struct Fixture {
    Buffer bytes{};
    StudioHeaderV10 header{};
    SectionDirectory directory{};
};

Fixture fixture() {
    Fixture f{};
    f.header.length = static_cast<std::int32_t>(kFileSize);
    f.header.num_body_parts = 1;
    f.header.body_part_index = static_cast<std::int32_t>(kBodyPartOffset);
    f.directory = build_section_directory(f.header);

    put_name(f.bytes, kBodyPartOffset, "body");
    put_i32(f.bytes, kBodyPartOffset + 64, 1);
    put_i32(f.bytes, kBodyPartOffset + 68, 1);
    put_i32(f.bytes, kBodyPartOffset + 72, static_cast<std::int32_t>(kSubModelOffset));
    return f;
}

bool reads_valid_body_part() {
    const auto f = fixture();
    const auto result = read_studio_body_parts_v10(f.bytes, f.header, f.directory);
    return result && result.body_parts.size() == 1
        && result.body_parts[0].name[0] == 'b'
        && result.body_parts[0].num_models == 1
        && result.body_parts[0].base == 1
        && result.body_parts[0].model_index == static_cast<std::int32_t>(kSubModelOffset);
}

bool rejects_negative_model_count() {
    auto f = fixture();
    put_i32(f.bytes, kBodyPartOffset + 64, -1);
    const auto result = read_studio_body_parts_v10(f.bytes, f.header, f.directory);
    return !result && result.error == BodyPartReadError::InvalidModelCount;
}

bool rejects_submodel_offset_inside_header() {
    auto f = fixture();
    put_i32(f.bytes, kBodyPartOffset + 72, 100);
    const auto result = read_studio_body_parts_v10(f.bytes, f.header, f.directory);
    return !result && result.error == BodyPartReadError::InvalidSubModelOffset;
}

bool rejects_truncated_submodel_array() {
    auto f = fixture();
    put_i32(f.bytes, kBodyPartOffset + 64, 2);
    const auto result = read_studio_body_parts_v10(f.bytes, f.header, f.directory);
    return !result && result.error == BodyPartReadError::InvalidSubModelRange;
}

bool rejects_bad_directory_range() {
    auto f = fixture();
    f.directory.sections[0].size = 75;
    const auto result = read_studio_body_parts_v10(f.bytes, f.header, f.directory);
    return !result && result.error == BodyPartReadError::InvalidDirectory;
}

bool accepts_empty_body_parts() {
    auto f = fixture();
    f.header.num_body_parts = 0;
    const auto result = read_studio_body_parts_v10(f.bytes, f.header, SectionDirectory{});
    return result && result.body_parts.empty();
}

bool rejects_short_input() {
    auto f = fixture();
    const auto short_bytes = std::span<const std::byte>{f.bytes.data(), f.bytes.size() - 1};
    const auto result = read_studio_body_parts_v10(short_bytes, f.header, f.directory);
    return !result && result.error == BodyPartReadError::FileTooSmall;
}

} // namespace

int main() {
    return reads_valid_body_part()
        && rejects_negative_model_count()
        && rejects_submodel_offset_inside_header()
        && rejects_truncated_submodel_array()
        && rejects_bad_directory_range()
        && accepts_empty_body_parts()
        && rejects_short_input()
        ? 0 : 1;
}
