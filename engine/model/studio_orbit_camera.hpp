#pragma once

#include "model/studio_model_document.hpp"

namespace sx::model {

struct StudioOrbitCameraV10 {
    StudioVector3V10 target{};
    float yaw_degrees{};
    float pitch_degrees{20.0f};
    float distance{10.0f};

    [[nodiscard]] bool frame(const StudioModelFrameV10& parameters) noexcept;
    [[nodiscard]] bool orbit(float yaw_delta_degrees, float pitch_delta_degrees) noexcept;
    [[nodiscard]] bool zoom(float distance_factor) noexcept;
    [[nodiscard]] bool pan(float horizontal, float vertical) noexcept;
    [[nodiscard]] StudioVector3V10 eye_position() const noexcept;
};

} // namespace sx::model
