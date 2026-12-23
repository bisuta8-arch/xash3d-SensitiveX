#pragma once

#include "model/studio_model_document.hpp"
#include "model/studio_orbit_camera.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace sx::model {

struct StudioSoftwareRenderOptionsV10 {
    std::array<std::uint8_t, 4> clear_color{24, 27, 32, 255};
    float vertical_fov_degrees{45.0f};
    float near_plane{0.01f};
    float far_plane{100000.0f};
};

struct StudioSoftwareFrameV10 {
    std::uint32_t width{};
    std::uint32_t height{};
    std::vector<std::uint8_t> rgba{};
};

enum class StudioSoftwareRenderErrorV10 : std::uint8_t {
    None = 0,
    ModelNotLoaded,
    InvalidDimensions,
    InvalidCamera,
    InvalidOptions,
    AllocationFailure
};

struct StudioSoftwareRenderResultV10 {
    StudioSoftwareFrameV10 frame{};
    StudioSoftwareRenderErrorV10 error{StudioSoftwareRenderErrorV10::None};

    [[nodiscard]] bool has_value() const noexcept {
        return error == StudioSoftwareRenderErrorV10::None;
    }
    [[nodiscard]] explicit operator bool() const noexcept { return has_value(); }
};

// CPU reference renderer: depth-tested, perspective-correct textured triangles.
// Texture filtering is nearest-neighbour and UVs repeat, matching classic model-viewer use.
[[nodiscard]] StudioSoftwareRenderResultV10 render_studio_model_software_v10(
    const StudioModelDocument& document,
    const StudioOrbitCameraV10& camera,
    std::uint32_t width,
    std::uint32_t height,
    const StudioSoftwareRenderOptionsV10& options = {}) noexcept;

} // namespace sx::model
