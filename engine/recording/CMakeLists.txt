add_library(tle_recording STATIC
    src/Recording.cpp
    src/Replay.cpp
)
target_include_directories(tle_recording PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(tle_recording PUBLIC tle_simulation)
target_compile_features(tle_recording PUBLIC cxx_std_20)
set_target_properties(tle_recording PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
include(${PROJECT_SOURCE_DIR}/cmake/CompilerWarnings.cmake)
tle_enable_warnings(tle_recording)
