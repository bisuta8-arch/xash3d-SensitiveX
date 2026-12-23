cmake_minimum_required(VERSION 3.25)

project(SensitiveX
    VERSION 0.1.0
    DESCRIPTION "GoldSrc model viewer and texture editing toolkit"
    LANGUAGES CXX
)

include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(sx_foundation STATIC
    engine/foundation/foundation.cpp
    engine/foundation/byte_reader.cpp
)

target_include_directories(sx_foundation
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/engine
)

add_library(sx_texture STATIC
    engine/texture/texture_document.cpp
    engine/texture/image_io.cpp
    engine/texture/bmp_codec.cpp
    engine/texture/texture_edit_buffer.cpp
    engine/texture/brush_engine.cpp
    engine/texture/texture_selection.cpp
)

target_include_directories(sx_texture
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/engine
)

add_executable(test_texture_edit_buffer tests/texture/test_texture_edit_buffer.cpp)
target_link_libraries(test_texture_edit_buffer PRIVATE sx_texture)

add_executable(test_brush_engine tests/texture/test_brush_engine.cpp)
target_link_libraries(test_brush_engine PRIVATE sx_texture)

add_executable(test_texture_selection tests/texture/test_texture_selection.cpp)
target_link_libraries(test_texture_selection PRIVATE sx_texture)

add_executable(test_bmp_codec tests/texture/test_bmp_codec.cpp)
target_link_libraries(test_bmp_codec PRIVATE sx_texture)

add_executable(test_foundation tests/foundation/test_foundation.cpp)
target_link_libraries(test_foundation PRIVATE sx_foundation)

add_executable(test_byte_reader tests/foundation/test_byte_reader.cpp)
target_link_libraries(test_byte_reader PRIVATE sx_foundation)

add_library(sx_model STATIC
    engine/model/studio_header.cpp
    engine/model/section_directory.cpp
    engine/model/section_reader.cpp
    engine/model/bone_hierarchy_validator.cpp
    engine/model/body_part_reader.cpp
    engine/model/sub_model_reader.cpp
    engine/model/mesh_reader.cpp
    engine/model/triangle_command_reader.cpp
    engine/model/vertex_reader.cpp
    engine/model/normal_reader.cpp
    engine/model/geometry_assembler.cpp
    engine/model/texture_reader.cpp
    engine/model/texture_decoder.cpp
    engine/model/skin_family_reader.cpp
    engine/model/skin_family_selection.cpp
)

target_include_directories(sx_model
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/engine
)

target_link_libraries(sx_model PUBLIC sx_foundation)

add_library(sx_palette STATIC
    engine/palette/goldsrc_palette.cpp
    engine/palette/palette_manager.cpp
    engine/palette/studio_texture_palette_adapter.cpp
    engine/palette/studio_texture_palette_session.cpp
)

target_include_directories(sx_palette
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/engine
)

target_link_libraries(sx_palette PUBLIC sx_model)

add_library(sx_document STATIC
    engine/model/studio_model_document.cpp
    engine/model/studio_orbit_camera.cpp
    engine/model/studio_software_renderer.cpp
)

target_include_directories(sx_document
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/engine
)

target_link_libraries(sx_document PUBLIC sx_palette)

add_executable(test_palette_manager tests/palette/test_palette_manager.cpp)
target_link_libraries(test_palette_manager PRIVATE sx_palette)

add_executable(test_studio_texture_palette_adapter
    tests/palette/test_studio_texture_palette_adapter.cpp
)
target_link_libraries(test_studio_texture_palette_adapter PRIVATE sx_palette)

add_executable(test_studio_texture_palette_session
    tests/palette/test_studio_texture_palette_session.cpp
)
target_link_libraries(test_studio_texture_palette_session PRIVATE sx_palette)

add_executable(test_studio_header tests/model/test_studio_header.cpp)
target_link_libraries(test_studio_header PRIVATE sx_model)

add_executable(test_section_directory tests/model/test_section_directory.cpp)
target_link_libraries(test_section_directory PRIVATE sx_model)

add_executable(test_section_reader tests/model/test_section_reader.cpp)
target_link_libraries(test_section_reader PRIVATE sx_model)

add_executable(test_bone_hierarchy_validator tests/model/test_bone_hierarchy_validator.cpp)
target_link_libraries(test_bone_hierarchy_validator PRIVATE sx_model)

add_executable(test_body_part_reader tests/model/test_body_part_reader.cpp)
target_link_libraries(test_body_part_reader PRIVATE sx_model)

add_executable(test_sub_model_reader tests/model/test_sub_model_reader.cpp)
target_link_libraries(test_sub_model_reader PRIVATE sx_model)

add_executable(test_mesh_reader tests/model/test_mesh_reader.cpp)
target_link_libraries(test_mesh_reader PRIVATE sx_model)

add_executable(test_triangle_command_reader tests/model/test_triangle_command_reader.cpp)
target_link_libraries(test_triangle_command_reader PRIVATE sx_model)

add_executable(test_vertex_reader tests/model/test_vertex_reader.cpp)
target_link_libraries(test_vertex_reader PRIVATE sx_model)

add_executable(test_normal_reader tests/model/test_normal_reader.cpp)
target_link_libraries(test_normal_reader PRIVATE sx_model)

add_executable(test_geometry_assembler tests/model/test_geometry_assembler.cpp)
target_link_libraries(test_geometry_assembler PRIVATE sx_model)

add_executable(test_texture_reader tests/model/test_texture_reader.cpp)
target_link_libraries(test_texture_reader PRIVATE sx_model)

add_executable(test_texture_decoder tests/model/test_texture_decoder.cpp)
target_link_libraries(test_texture_decoder PRIVATE sx_model)

add_executable(test_skin_family_reader tests/model/test_skin_family_reader.cpp)
target_link_libraries(test_skin_family_reader PRIVATE sx_model)

add_executable(test_skin_family_selection tests/model/test_skin_family_selection.cpp)
target_link_libraries(test_skin_family_selection PRIVATE sx_model)

add_executable(test_studio_model_document tests/model/test_studio_model_document.cpp)
target_link_libraries(test_studio_model_document PRIVATE sx_document)

add_executable(test_studio_orbit_camera tests/model/test_studio_orbit_camera.cpp)
target_link_libraries(test_studio_orbit_camera PRIVATE sx_document)

add_executable(test_studio_software_renderer tests/model/test_studio_software_renderer.cpp)
target_link_libraries(test_studio_software_renderer PRIVATE sx_document)

if(BUILD_TESTING)
    add_test(NAME texture.edit_buffer COMMAND test_texture_edit_buffer)
    add_test(NAME texture.brush_engine COMMAND test_brush_engine)
    add_test(NAME texture.selection COMMAND test_texture_selection)
    add_test(NAME texture.bmp_codec COMMAND test_bmp_codec)
    add_test(NAME foundation.basic COMMAND test_foundation)
    add_test(NAME foundation.byte_reader COMMAND test_byte_reader)
    add_test(NAME model.studio_header COMMAND test_studio_header)
    add_test(NAME model.section_directory COMMAND test_section_directory)
    add_test(NAME model.section_reader COMMAND test_section_reader)
    add_test(NAME model.bone_hierarchy_validator COMMAND test_bone_hierarchy_validator)
    add_test(NAME model.body_part_reader COMMAND test_body_part_reader)
    add_test(NAME model.sub_model_reader COMMAND test_sub_model_reader)
    add_test(NAME model.mesh_reader COMMAND test_mesh_reader)
    add_test(NAME model.triangle_command_reader COMMAND test_triangle_command_reader)
    add_test(NAME model.vertex_reader COMMAND test_vertex_reader)
    add_test(NAME model.normal_reader COMMAND test_normal_reader)
    add_test(NAME model.geometry_assembler COMMAND test_geometry_assembler)
    add_test(NAME model.texture_reader COMMAND test_texture_reader)
    add_test(NAME model.texture_decoder COMMAND test_texture_decoder)
    add_test(NAME model.skin_family_reader COMMAND test_skin_family_reader)
    add_test(NAME model.skin_family_selection COMMAND test_skin_family_selection)
    add_test(NAME model.studio_model_document COMMAND test_studio_model_document)
    add_test(NAME model.studio_orbit_camera COMMAND test_studio_orbit_camera)
    add_test(NAME model.studio_software_renderer COMMAND test_studio_software_renderer)
    add_test(NAME palette.manager COMMAND test_palette_manager)
    add_test(NAME palette.studio_texture_adapter COMMAND test_studio_texture_palette_adapter)
    add_test(NAME palette.studio_texture_session COMMAND test_studio_texture_palette_session)
endif()
