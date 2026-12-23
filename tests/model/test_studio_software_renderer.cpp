#include "model/studio_software_renderer.hpp"

#include <iostream>

int main() {
    using namespace sx::model;
    StudioModelDocument document;
    StudioOrbitCameraV10 camera;
    auto result=render_studio_model_software_v10(document,camera,64,64);
    if (result.error!=StudioSoftwareRenderErrorV10::ModelNotLoaded) return 1;
    if (result.frame.width!=0 || !result.frame.rgba.empty()) return 2;
    std::cout << "studio software renderer validation tests passed\n";
    return 0;
}
