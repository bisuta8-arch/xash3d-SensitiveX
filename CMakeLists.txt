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
)

target_include_directories(sx_foundation
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/engine
)

add_executable(test_foundation
    tests/foundation/test_foundation.cpp
)

target_link_libraries(test_foundation
    PRIVATE
        sx_foundation
)

if(BUILD_TESTING)
    add_test(NAME foundation.basic COMMAND test_foundation)
endif()
