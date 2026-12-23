#include "model/studio_orbit_camera.hpp"

#include <algorithm>
#include <cmath>

namespace sx::model {
namespace {
constexpr float pi = 3.14159265358979323846f;
constexpr float min_distance = 0.001f;
constexpr float max_distance = 1000000.0f;
constexpr float max_pitch = 89.0f;
}

bool StudioOrbitCameraV10::frame(const StudioModelFrameV10& parameters) noexcept {
    if (!std::isfinite(parameters.target.x) || !std::isfinite(parameters.target.y)
        || !std::isfinite(parameters.target.z)
        || !std::isfinite(parameters.camera_distance)
        || parameters.camera_distance <= 0.0f)
        return false;
    target = parameters.target;
    distance = std::clamp(parameters.camera_distance, min_distance, max_distance);
    yaw_degrees = 0.0f;
    pitch_degrees = 20.0f;
    return true;
}

bool StudioOrbitCameraV10::orbit(
    float yaw_delta_degrees, float pitch_delta_degrees) noexcept {
    if (!std::isfinite(yaw_delta_degrees) || !std::isfinite(pitch_delta_degrees))
        return false;
    yaw_degrees = std::remainder(yaw_degrees + yaw_delta_degrees, 360.0f);
    pitch_degrees = std::clamp(pitch_degrees + pitch_delta_degrees, -max_pitch, max_pitch);
    return true;
}

bool StudioOrbitCameraV10::zoom(float distance_factor) noexcept {
    if (!std::isfinite(distance_factor) || distance_factor <= 0.0f)
        return false;
    distance = std::clamp(distance * distance_factor, min_distance, max_distance);
    return true;
}

bool StudioOrbitCameraV10::pan(float horizontal, float vertical) noexcept {
    if (!std::isfinite(horizontal) || !std::isfinite(vertical)
        || !std::isfinite(distance) || !std::isfinite(yaw_degrees)
        || !std::isfinite(pitch_degrees))
        return false;
    const float yaw = yaw_degrees * (pi / 180.0f);
    const float pitch = pitch_degrees * (pi / 180.0f);
    const float right_x = -std::sin(yaw);
    const float right_y = std::cos(yaw);
    const float up_x = -std::sin(pitch) * std::cos(yaw);
    const float up_y = -std::sin(pitch) * std::sin(yaw);
    const float up_z = std::cos(pitch);
    target.x += distance * (horizontal * right_x + vertical * up_x);
    target.y += distance * (horizontal * right_y + vertical * up_y);
    target.z += distance * vertical * up_z;
    return std::isfinite(target.x) && std::isfinite(target.y) && std::isfinite(target.z);
}

StudioVector3V10 StudioOrbitCameraV10::eye_position() const noexcept {
    const float yaw = yaw_degrees * (pi / 180.0f);
    const float pitch = pitch_degrees * (pi / 180.0f);
    const float horizontal = distance * std::cos(pitch);
    return {
        target.x + horizontal * std::cos(yaw),
        target.y + horizontal * std::sin(yaw),
        target.z + distance * std::sin(pitch)
    };
}

} // namespace sx::model
