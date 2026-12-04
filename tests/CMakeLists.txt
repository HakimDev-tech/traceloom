add_executable(tle_tests unit/AtomicFileTests.cpp unit/Extent2DTests.cpp unit/SimulationTests.cpp unit/RecordingTests.cpp unit/GameplayTests.cpp unit/InputTests.cpp unit/SaveTests.cpp unit/ProfileCodecTests.cpp unit/LocalizationTests.cpp game/LevelCatalogTests.cpp game/TouchControlLayoutTests.cpp)
target_link_libraries(tle_tests PRIVATE tle_core tle_simulation tle_recording tle_gameplay tle_input traceloom_content GTest::gtest_main)
target_compile_features(tle_tests PRIVATE cxx_std_20)
set_target_properties(tle_tests PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)

# The unit-test executable is launched by GoogleTest discovery before CTest
# can report individual tests. On MinGW, avoid depending on GCC runtime DLLs
# being found through the caller's PATH; the test binary is self-contained
# with respect to the MinGW C/C++ runtimes.
if(MINGW)
    target_link_options(tle_tests PRIVATE -static -static-libgcc -static-libstdc++)
endif()

include(${PROJECT_SOURCE_DIR}/cmake/CompilerWarnings.cmake)
tle_enable_warnings(tle_tests)
if(WIN32 AND TLE_BUILD_GAME)
    # GoogleTest discovery launches tle_tests.exe from its own output directory.
    # Keep the game DLLs beside it for Windows test-process discovery; MinGW runtime DLLs are deployed by tle_enable_warnings().
    add_custom_command(TARGET tle_tests POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:traceloom_game>
            $<TARGET_FILE_DIR:tle_tests>
        COMMAND_EXPAND_LISTS
        VERBATIM)
endif()

include(GoogleTest)
gtest_discover_tests(tle_tests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS "unit;headless")

find_package(Python3 COMPONENTS Interpreter REQUIRED)
add_executable(tle_canonical_recording determinism/canonical_recording.cpp)
target_link_libraries(tle_canonical_recording PRIVATE tle_recording)
target_compile_features(tle_canonical_recording PRIVATE cxx_std_20)
set_target_properties(tle_canonical_recording PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
tle_enable_warnings(tle_canonical_recording)
add_test(NAME canonical_recording_fixture
    COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tests/determinism/verify_fixture.py
            $<TARGET_FILE:tle_canonical_recording>
            ${PROJECT_SOURCE_DIR}/tests/determinism/canonical_recording.hex)
set_tests_properties(canonical_recording_fixture PROPERTIES LABELS "determinism;cross-platform")

if(TLE_BUILD_GAME)
    add_executable(tle_sdl_platform_smoke platform/SDLPlatformSmoke.cpp)
    target_link_libraries(tle_sdl_platform_smoke PRIVATE tle_platform tle_gameplay SDL3::SDL3)
    target_compile_features(tle_sdl_platform_smoke PRIVATE cxx_std_20)
    set_target_properties(tle_sdl_platform_smoke PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
    tle_enable_warnings(tle_sdl_platform_smoke)
    add_test(NAME sdl_platform_smoke COMMAND tle_sdl_platform_smoke)

    if(NOT ANDROID)
        add_executable(tle_ui_gameplay_automation ui_SDLGameplayAutomation.cpp ${PROJECT_SOURCE_DIR}/game/src/GameApplication.cpp)
        target_link_libraries(tle_ui_gameplay_automation PRIVATE tle_platform tle_input tle_gameplay tle_simulation traceloom_content SDL3::SDL3 SDL3_ttf::SDL3_ttf SDL3_mixer::SDL3_mixer)
        target_compile_features(tle_ui_gameplay_automation PRIVATE cxx_std_20)
        set_target_properties(tle_ui_gameplay_automation PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
        tle_enable_warnings(tle_ui_gameplay_automation)
        add_custom_command(TARGET tle_ui_gameplay_automation POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${PROJECT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:tle_ui_gameplay_automation>/assets
            VERBATIM)
        if(WIN32)
            add_custom_command(TARGET tle_ui_gameplay_automation POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:tle_ui_gameplay_automation> $<TARGET_FILE_DIR:tle_ui_gameplay_automation>
                COMMAND_EXPAND_LISTS VERBATIM)
        endif()
        add_test(NAME ui_gameplay_automation COMMAND tle_ui_gameplay_automation)
        set_tests_properties(ui_gameplay_automation PROPERTIES TIMEOUT 30 LABELS "ui;integration" ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;SDL_RENDER_DRIVER=software")
    endif()
    set_tests_properties(sdl_platform_smoke PROPERTIES LABELS "integration;platform")
    if(WIN32)
        add_custom_command(TARGET tle_sdl_platform_smoke POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:tle_sdl_platform_smoke> $<TARGET_FILE_DIR:tle_sdl_platform_smoke>
            COMMAND_EXPAND_LISTS VERBATIM)
    endif()
    if(UNIX AND NOT APPLE)
        set_tests_properties(sdl_platform_smoke PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
    endif()
endif()
