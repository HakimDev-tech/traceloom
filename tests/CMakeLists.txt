add_executable(tle_tests unit/AtomicFileTests.cpp unit/Extent2DTests.cpp unit/SimulationTests.cpp unit/RecordingTests.cpp unit/GameplayTests.cpp unit/GameplayTapeTests.cpp unit/GameplayTapeRecorderTests.cpp unit/TypedEchoSystemTests.cpp unit/TypedSaveV2Tests.cpp unit/TypedGameplayLifecycleTests.cpp unit/InputTests.cpp unit/SaveTests.cpp unit/ProfileCodecTests.cpp unit/LocalizationTests.cpp game/LevelCatalogTests.cpp game/TouchControlLayoutTests.cpp game/GameplayLayoutTests.cpp)
target_link_libraries(tle_tests PRIVATE tle_core tle_simulation tle_recording tle_gameplay tle_input traceloom_content traceloom_presentation GTest::gtest_main)
target_compile_features(tle_tests PRIVATE cxx_std_20)
set_target_properties(tle_tests PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
include(${PROJECT_SOURCE_DIR}/cmake/CompilerWarnings.cmake)
tle_enable_warnings(tle_tests)

if(WIN32 AND TLE_BUILD_GAME)
    # Keep the test executable runnable during GoogleTest discovery on Windows.
    # The game dependency graph builds SDL as shared libraries; copy the runtime
    # set beside the test binary so CTest can launch it from its own working dir.
    add_custom_command(TARGET tle_tests POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3>
            $<TARGET_FILE:SDL3_ttf::SDL3_ttf>
            $<TARGET_FILE:SDL3_mixer::SDL3_mixer>
            $<TARGET_FILE_DIR:tle_tests>
        COMMAND_EXPAND_LISTS VERBATIM)
    add_custom_command(TARGET tle_tests POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:tle_tests>
            $<TARGET_FILE_DIR:tle_tests>
        COMMAND_EXPAND_LISTS VERBATIM)
endif()

# Run the GoogleTest executable directly instead of spawning it once for
# dynamic test discovery. On Windows Debug, --gtest_list_tests can stall while
# loading the SDL runtime even though the test binary itself builds correctly.
# GoogleTest still executes and reports every registered case in one CTest test.
add_test(NAME tle_unit_tests COMMAND tle_tests)
set_tests_properties(tle_unit_tests PROPERTIES LABELS "unit;headless" TIMEOUT 120)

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
        target_link_libraries(tle_ui_gameplay_automation PRIVATE tle_platform tle_input tle_gameplay tle_simulation traceloom_content traceloom_presentation SDL3::SDL3 SDL3_ttf::SDL3_ttf SDL3_mixer::SDL3_mixer)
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
