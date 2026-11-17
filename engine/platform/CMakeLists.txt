add_library(tle_platform STATIC
    src/Application.cpp
)

target_include_directories(tle_platform
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(tle_platform
    PUBLIC tle_core
    PRIVATE SDL3::SDL3
)

target_compile_features(tle_platform PUBLIC cxx_std_20)
set_target_properties(tle_platform PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

include(${PROJECT_SOURCE_DIR}/cmake/CompilerWarnings.cmake)
tle_enable_warnings(tle_platform)
