#pragma once

#include <cstdint>

namespace sx::model {

struct StudioVector3V10 {
    float x{};
    float y{};
    float z{};
};

struct StudioVertexV10 {
    std::uint8_t bone_index{};
    StudioVector3V10 position{};
};

struct StudioNormalV10 {
    std::uint8_t bone_index{};
    StudioVector3V10 direction{};
};

} // namespace sx::model
