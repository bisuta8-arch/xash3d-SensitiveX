cmake_minimum_required(VERSION 3.25)
project(SensitiveX VERSION 0.1.0 DESCRIPTION "GoldSrc model viewer and texture editing toolkit" LANGUAGES CXX)
include(CTest)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

add_library(sx_foundation STATIC engine/foundation/foundation.cpp engine/foundation/byte_reader.cpp)
target_include_directories(sx_foundation PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/engine)

add_library(sx_texture STATIC
    engine/texture/texture_document.cpp engine/texture/image_io.cpp engine/texture/bmp_codec.cpp
    engine/texture/texture_edit_buffer.cpp engine/texture/brush_engine.cpp engine/texture/texture_selection.cpp)
target_include_directories(sx_texture PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/engine)

add_library(sx_model STATIC
    engine/model/studio_header.cpp engine/model/section_directory.cpp engine/model/section_reader.cpp
    engine/model/bone_hierarchy_validator.cpp engine/model/body_part_reader.cpp engine/model/sub_model_reader.cpp
    engine/model/mesh_reader.cpp engine/model/triangle_command_reader.cpp engine/model/vertex_reader.cpp
    engine/model/normal_reader.cpp engine/model/geometry_assembler.cpp engine/model/texture_reader.cpp
    engine/model/texture_decoder.cpp engine/model/skin_family_reader.cpp engine/model/skin_family_selection.cpp)
target_include_directories(sx_model PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/engine)
target_link_libraries(sx_model PUBLIC sx_foundation)

add_library(sx_palette STATIC
    engine/palette/goldsrc_palette.cpp engine/palette/palette_manager.cpp
    engine/palette/studio_texture_palette_adapter.cpp engine/palette/studio_texture_palette_session.cpp)
target_include_directories(sx_palette PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/engine)
target_link_libraries(sx_palette PUBLIC sx_model)

add_library(sx_document STATIC
    engine/model/studio_model_document.cpp engine/model/studio_orbit_camera.cpp
    engine/model/studio_software_renderer.cpp)
target_include_directories(sx_document PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/engine)
target_link_libraries(sx_document PUBLIC sx_palette)

if(ANDROID)
    add_library(sensitivex_native SHARED applications/android/sensitivex_jni.cpp)
    target_link_libraries(sensitivex_native PRIVATE sx_document sx_texture android log)
endif()

function(sx_add_test target source library test_name)
    add_executable(${target} ${source})
    target_link_libraries(${target} PRIVATE ${library})
    if(BUILD_TESTING)
        add_test(NAME ${test_name} COMMAND ${target})
    endif()
endfunction()

sx_add_test(test_texture_edit_buffer tests/texture/test_texture_edit_buffer.cpp sx_texture texture.edit_buffer)
sx_add_test(test_brush_engine tests/texture/test_brush_engine.cpp sx_texture texture.brush_engine)
sx_add_test(test_texture_selection tests/texture/test_texture_selection.cpp sx_texture texture.selection)
sx_add_test(test_bmp_codec tests/texture/test_bmp_codec.cpp sx_texture texture.bmp_codec)
sx_add_test(test_foundation tests/foundation/test_foundation.cpp sx_foundation foundation.basic)
sx_add_test(test_byte_reader tests/foundation/test_byte_reader.cpp sx_foundation foundation.byte_reader)
sx_add_test(test_palette_manager tests/palette/test_palette_manager.cpp sx_palette palette.manager)
sx_add_test(test_studio_texture_palette_adapter tests/palette/test_studio_texture_palette_adapter.cpp sx_palette palette.studio_texture_adapter)
sx_add_test(test_studio_texture_palette_session tests/palette/test_studio_texture_palette_session.cpp sx_palette palette.studio_texture_session)
sx_add_test(test_studio_header tests/model/test_studio_header.cpp sx_model model.studio_header)
sx_add_test(test_section_directory tests/model/test_section_directory.cpp sx_model model.section_directory)
sx_add_test(test_section_reader tests/model/test_section_reader.cpp sx_model model.section_reader)
sx_add_test(test_bone_hierarchy_validator tests/model/test_bone_hierarchy_validator.cpp sx_model model.bone_hierarchy_validator)
sx_add_test(test_body_part_reader tests/model/test_body_part_reader.cpp sx_model model.body_part_reader)
sx_add_test(test_sub_model_reader tests/model/test_sub_model_reader.cpp sx_model model.sub_model_reader)
sx_add_test(test_mesh_reader tests/model/test_mesh_reader.cpp sx_model model.mesh_reader)
sx_add_test(test_triangle_command_reader tests/model/test_triangle_command_reader.cpp sx_model model.triangle_command_reader)
sx_add_test(test_vertex_reader tests/model/test_vertex_reader.cpp sx_model model.vertex_reader)
sx_add_test(test_normal_reader tests/model/test_normal_reader.cpp sx_model model.normal_reader)
sx_add_test(test_geometry_assembler tests/model/test_geometry_assembler.cpp sx_model model.geometry_assembler)
sx_add_test(test_texture_reader tests/model/test_texture_reader.cpp sx_model model.texture_reader)
sx_add_test(test_texture_decoder tests/model/test_texture_decoder.cpp sx_model model.texture_decoder)
sx_add_test(test_skin_family_reader tests/model/test_skin_family_reader.cpp sx_model model.skin_family_reader)
sx_add_test(test_skin_family_selection tests/model/test_skin_family_selection.cpp sx_model model.skin_family_selection)
sx_add_test(test_studio_model_document tests/model/test_studio_model_document.cpp sx_document model.studio_model_document)
sx_add_test(test_studio_orbit_camera tests/model/test_studio_orbit_camera.cpp sx_document model.studio_orbit_camera)
sx_add_test(test_studio_software_renderer tests/model/test_studio_software_renderer.cpp sx_document model.studio_software_renderer)
