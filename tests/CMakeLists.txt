add_executable(tle_tests
    unit/Extent2DTests.cpp
    unit/SimulationTests.cpp
    unit/RecordingTests.cpp
)

target_link_libraries(tle_tests
    PRIVATE
        tle_core
        tle_simulation
        tle_recording
        GTest::gtest_main
)

target_compile_features(tle_tests PRIVATE cxx_std_20)
set_target_properties(tle_tests PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

include(${PROJECT_SOURCE_DIR}/cmake/CompilerWarnings.cmake)
tle_enable_warnings(tle_tests)

include(GoogleTest)
gtest_discover_tests(tle_tests
    DISCOVERY_MODE PRE_TEST
    PROPERTIES LABELS "unit;headless"
)
