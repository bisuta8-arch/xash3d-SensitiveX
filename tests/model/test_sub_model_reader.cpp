#include "model/sub_model_reader.hpp"

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>

namespace {

using namespace sx::model;

constexpr std::size_t kSubModelOffset = 244;
constexpr std::size_t kMeshOffset = kSubModelOffset + 112;
constexpr std::size_t kVertexInfoOffset = kMeshOffset + 20;
constexpr std::size_t kVertexOffset = kVertexInfoOffset + 1;
constexpr std::size_t kNormalInfoOffset = kVertexOffset + 12;
constexpr std::size_t kNormalOffset = kNormalInfoOffset + 1;
constexpr std::size_t kFileSize = kNormalOffset + 12;
using Buffer = std::array<std::byte, kFileSize>;

void put_u32(Buffer& bytes, std::size_t offset, std::uint32_t value) {
    for (std::size_t i = 0; i < 4; ++i) {
        bytes[offset + i] = static_cast<std::byte>((value >> (i * 8)) & 0xffU);
    }
}

void put_i32(Buffer& bytes, std::size_t offset, std::int32_t value) {
    put_u32(bytes, offset, static_cast<std::uint32_t>(value));
}

void put_f32(Buffer& bytes, std::size_t offset, float value) {
    put_u32(bytes, offset, std::bit_cast<std::uint32_t>(value));
}

void put_name(Buffer& bytes, std::size_t offset, const char* name) {
    for (std::size_t i = 0; name[i] != '\0' && i < 64; ++i) {
        bytes[offset + i] = static_cast<std::byte>(name[i]);
    }
}

struct Fixture {
    Buffer bytes{};
    std::int32_t file_length{static_cast<std::int32_t>(kFileSize)};
    StudioBodyPartV10 body_part{};
};

Fixture fixture() {
    Fixture f{};
    f.body_part.num_models = 1;
    f.body_part.model_index = static_cast<std::int32_t>(kSubModelOffset);

    put_name(f.bytes, kSubModelOffset, "body");
    put_f32(f.bytes, kSubModelOffset + 68, 16.0f);
    put_i32(f.bytes, kSubModelOffset + 72, 1);
    put_i32(f.bytes, kSubModelOffset + 76, static_cast<std::int32_t>(kMeshOffset));
    put_i32(f.bytes, kSubModelOffset + 80, 1);
    put_i32(f.bytes, kSubModelOffset + 84, static_cast<std::int32_t>(kVertexInfoOffset));
    put_i32(f.bytes, kSubModelOffset + 88, static_cast<std::int32_t>(kVertexOffset));
    put_i32(f.bytes, kSubModelOffset + 92, 1);
    put_i32(f.bytes, kSubModelOffset + 96, static_cast<std::int32_t>(kNormalInfoOffset));
    put_i32(f.bytes, kSubModelOffset + 100, static_cast<std::int32_t>(kNormalOffset));
    put_i32(f.bytes, kSubModelOffset + 104, 0);
    put_i32(f.bytes, kSubModelOffset + 108, 0);
    return f;
}

bool reads_valid_submodel() {
    const auto f = fixture();
    const auto result = read_studio_sub_models_v10(
        f.bytes, f.file_length, std::span<const StudioBodyPartV10>{&f.body_part, 1});
    return result && result.sub_models.size() == 1
        && result.sub_models[0].name[0] == 'b'
        && result.sub_models[0].num_meshes == 1
        && result.sub_models[0].num_vertices == 1
        && result.sub_models[0].num_normals == 1;
}

bool rejects_negative_counts() {
    auto f = fixture();
    put_i32(f.bytes, kSubModelOffset + 80, -1);
    const auto result = read_studio_sub_models_v10(
        f.bytes, f.file_length, std::span<const StudioBodyPartV10>{&f.body_part, 1});
    return !result && result.error == SubModelReadError::InvalidCount;
}

bool rejects_mesh_array_out_of_bounds() {
    auto f = fixture();
    put_i32(f.bytes, kSubModelOffset + 76, static_cast<std::int32_t>(kFileSize - 4));
    const auto result = read_studio_sub_models_v10(
        f.bytes, f.file_length, std::span<const StudioBodyPartV10>{&f.body_part, 1});
    return !result && result.error == SubModelReadError::InvalidArrayRange;
}

bool rejects_vertex_array_out_of_bounds() {
    auto f = fixture();
    put_i32(f.bytes, kSubModelOffset + 88, static_cast<std::int32_t>(kFileSize - 4));
    const auto result = read_studio_sub_models_v10(
        f.bytes, f.file_length, std::span<const StudioBodyPartV10>{&f.body_part, 1});
    return !result && result.error == SubModelReadError::InvalidArrayRange;
}

bool rejects_invalid_submodel_range() {
    auto f = fixture();
    f.body_part.model_index = static_cast<std::int32_t>(kFileSize - 20);
    const auto result = read_studio_sub_models_v10(
        f.bytes, f.file_length, std::span<const StudioBodyPartV10>{&f.body_part, 1});
    return !result && result.error == SubModelReadError::InvalidSubModelRange;
}

bool rejects_short_input() {
    auto f = fixture();
    const auto short_input = std::span<const std::byte>{f.bytes.data(), f.bytes.size() - 1};
    const auto result = read_studio_sub_models_v10(
        short_input, f.file_length, std::span<const StudioBodyPartV10>{&f.body_part, 1});
    return !result && result.error == SubModelReadError::FileTooSmall;
}

bool accepts_no_submodels() {
    const std::array<std::byte, 244> empty_file{};
    const std::array<StudioBodyPartV10, 1> parts{};
    const auto result = read_studio_sub_models_v10(
        empty_file, 244, parts);
    return result && result.sub_models.empty();
}

} // namespace

int main() {
    return reads_valid_submodel()
        && rejects_negative_counts()
        && rejects_mesh_array_out_of_bounds()
        && rejects_vertex_array_out_of_bounds()
        && rejects_invalid_submodel_range()
        && rejects_short_input()
        && accepts_no_submodels()
        ? 0 : 1;
}
