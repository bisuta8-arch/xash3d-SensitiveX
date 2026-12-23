#include "model/studio_orbit_camera.hpp"

#include <cmath>
#include <iostream>

int main() {
    using sx::model::StudioModelFrameV10;
    using sx::model::StudioOrbitCameraV10;

    StudioOrbitCameraV10 camera;
    if (!camera.frame(StudioModelFrameV10{{1.0f, 2.0f, 3.0f}, 2.0f, 8.0f}))
        return 1;
    auto eye = camera.eye_position();
    if (std::abs(eye.x - (1.0f + 8.0f * std::cos(20.0f * 0.01745329252f))) > 0.001f
        || std::abs(eye.y - 2.0f) > 0.001f)
        return 2;

    if (!camera.orbit(90.0f, 100.0f) || camera.pitch_degrees != 89.0f
        || std::abs(camera.yaw_degrees - 90.0f) > 0.001f)
        return 3;
    if (!camera.zoom(0.5f) || std::abs(camera.distance - 4.0f) > 0.001f)
        return 4;
    if (camera.zoom(0.0f) || camera.orbit(NAN, 0.0f))
        return 5;

    const auto before_pan = camera.target;
    if (!camera.pan(0.25f, -0.1f)
        || (camera.target.x == before_pan.x && camera.target.y == before_pan.y
            && camera.target.z == before_pan.z))
        return 6;

    if (!camera.zoom(0.00000001f) || camera.distance < 0.001f)
        return 7;
    if (camera.frame(StudioModelFrameV10{{NAN, 0.0f, 0.0f}, 1.0f, 2.0f}))
        return 8;

    std::cout << "studio orbit camera tests passed\n";
    return 0;
}
