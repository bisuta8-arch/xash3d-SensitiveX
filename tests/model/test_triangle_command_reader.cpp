#include "model/triangle_command_reader.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>

namespace {

using namespace sx::model;
constexpr std::size_t kStreamOffset = 244;
constexpr std::size_t kFileSize = kStreamOffset + 2 + 3 * 8 + 2;
using Buffer = std::array<std::byte, kFileSize>;

void put_i16(Buffer& bytes, std::size_t offset, std::int16_t value) {
    const auto raw = static_cast<std::uint16_t>(value);
    bytes[offset] = static_cast<std::byte>(raw & 0xffU);
    bytes[offset + 1] = static_cast<std::byte>((raw >> 8) & 0xffU);
}

void put_vertex(Buffer& bytes, std::size_t offset, std::int16_t vertex,
                std::int16_t normal, std::int16_t s, std::int16_t t) {
    put_i16(bytes, offset, vertex);
    put_i16(bytes, offset + 2, normal);
    put_i16(bytes, offset + 4, s);
    put_i16(bytes, offset + 6, t);
}

Buffer strip_fixture() {
    Buffer bytes{};
    put_i16(bytes, kStreamOffset, 3);
    put_vertex(bytes, kStreamOffset + 2, 0, 0, 0, 0);
    put_vertex(bytes, kStreamOffset + 10, 1, 1, 16, 0);
    put_vertex(bytes, kStreamOffset + 18, 2, 2, 16, 16);
    put_i16(bytes, kStreamOffset + 26, 0);
    return bytes;
}

bool reads_triangle_strip() {
    const auto bytes = strip_fixture();
    const auto result = read_studio_triangle_commands_v10(
        bytes, static_cast<std::int32_t>(bytes.size()),
        static_cast<std::int32_t>(kStreamOffset), 1, 3, 3);
    return result && result.groups.size() == 1
        && result.groups[0].type == TriangleGroupType::Strip
        && result.groups[0].vertices.size() == 3
        && result.triangle_count == 1
        && result.bytes_consumed == 28;
}

bool reads_triangle_fan() {
    auto bytes = strip_fixture();
    put_i16(bytes, kStreamOffset, -3);
    const auto result = read_studio_triangle_commands_v10(
        bytes, static_cast<std::int32_t>(bytes.size()),
        static_cast<std::int32_t>(kStreamOffset), 1, 3, 3);
    return result && result.groups.size() == 1
        && result.groups[0].type == TriangleGroupType::Fan;
}

bool rejects_invalid_vertex_index() {
    auto bytes = strip_fixture();
    put_vertex(bytes, kStreamOffset + 2, 3, 0, 0, 0);
    const auto result = read_studio_triangle_commands_v10(
        bytes, static_cast<std::int32_t>(bytes.size()),
        static_cast<std::int32_t>(kStreamOffset), 1, 3, 3);
    return !result && result.error == TriangleCommandReadError::InvalidVertexIndex;
}

bool rejects_invalid_normal_index() {
    auto bytes = strip_fixture();
    put_vertex(bytes, kStreamOffset + 2, 0, 3, 0, 0);
    const auto result = read_studio_triangle_commands_v10(
        bytes, static_cast<std::int32_t>(bytes.size()),
        static_cast<std::int32_t>(kStreamOffset), 1, 3, 3);
    return !result && result.error == TriangleCommandReadError::InvalidNormalIndex;
}

bool rejects_triangle_count_mismatch() {
    const auto bytes = strip_fixture();
    const auto result = read_studio_triangle_commands_v10(
        bytes, static_cast<std::int32_t>(bytes.size()),
        static_cast<std::int32_t>(kStreamOffset), 2, 3, 3);
    return !result && result.error == TriangleCommandReadError::TriangleCountMismatch;
}

bool rejects_missing_terminator() {
    auto bytes = strip_fixture();
    put_i16(bytes, kStreamOffset + 26, 1);
    const auto result = read_studio_triangle_commands_v10(
        bytes, static_cast<std::int32_t>(bytes.size()),
        static_cast<std::int32_t>(kStreamOffset), 1, 3, 3);
    return !result && result.error == TriangleCommandReadError::MissingTerminator;
}

bool rejects_group_with_too_few_vertices() {
    auto bytes = strip_fixture();
    put_i16(bytes, kStreamOffset, 2);
    const auto result = read_studio_triangle_commands_v10(
        bytes, static_cast<std::int32_t>(bytes.size()),
        static_cast<std::int32_t>(kStreamOffset), 1, 3, 3);
    return !result && result.error == TriangleCommandReadError::InvalidGroupSize;
}

bool accepts_empty_mesh() {
    const std::array<std::byte, 244> bytes{};
    const auto result = read_studio_triangle_commands_v10(bytes, 244, 0, 0, 0, 0);
    return result && result.groups.empty() && result.triangle_count == 0;
}

} // namespace

int main() {
    bool passed = true;
    const auto check = [&passed](const char* name, bool value) {
        if (!value) {
            std::cerr << "FAILED: " << name << '\\n';
            passed = false;
        }
    };
    check("reads_triangle_strip", reads_triangle_strip());
    check("reads_triangle_fan", reads_triangle_fan());
    check("rejects_invalid_vertex_index", rejects_invalid_vertex_index());
    check("rejects_invalid_normal_index", rejects_invalid_normal_index());
    check("rejects_triangle_count_mismatch", rejects_triangle_count_mismatch());
    check("rejects_missing_terminator", rejects_missing_terminator());
    check("rejects_group_with_too_few_vertices", rejects_group_with_too_few_vertices());
    check("accepts_empty_mesh", accepts_empty_mesh());
    return passed ? 0 : 1;
}
