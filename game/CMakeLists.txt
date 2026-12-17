add_library(traceloom_content STATIC src/LevelCatalog.cpp src/ProfileCodec.cpp src/Localization.cpp)
target_include_directories(traceloom_content PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(traceloom_content PUBLIC tle_gameplay)
target_compile_features(traceloom_content PUBLIC cxx_std_20)
set_target_properties(traceloom_content PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
include(${PROJECT_SOURCE_DIR}/cmake/CompilerWarnings.cmake)
tle_enable_warnings(traceloom_content)

add_library(traceloom_presentation STATIC src/presentation/GameplayLayout.cpp)
target_include_directories(traceloom_presentation PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_compile_features(traceloom_presentation PUBLIC cxx_std_20)
set_target_properties(traceloom_presentation PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
include(${PROJECT_SOURCE_DIR}/cmake/CompilerWarnings.cmake)
tle_enable_warnings(traceloom_presentation)

if(TLE_BUILD_GAME)
    if(ANDROID)
        add_library(main SHARED src/main.cpp src/GameApplication.cpp)
        target_link_libraries(main PRIVATE tle_platform tle_input tle_gameplay tle_simulation traceloom_content traceloom_presentation SDL3::SDL3 SDL3_ttf::SDL3_ttf SDL3_mixer::SDL3_mixer)
        target_compile_features(main PRIVATE cxx_std_20)
        set_target_properties(main PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
        tle_enable_warnings(main)
    else()
        add_executable(traceloom_game WIN32 src/main.cpp src/GameApplication.cpp)
        target_link_libraries(traceloom_game PRIVATE tle_platform tle_input tle_gameplay tle_simulation traceloom_content traceloom_presentation SDL3::SDL3 SDL3_ttf::SDL3_ttf SDL3_mixer::SDL3_mixer)
        target_compile_features(traceloom_game PRIVATE cxx_std_20)
        set_target_properties(traceloom_game PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
        tle_enable_warnings(traceloom_game)
        add_custom_command(TARGET traceloom_game POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${PROJECT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:traceloom_game>/assets
            VERBATIM)
        if(WIN32)
            add_custom_command(TARGET traceloom_game POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:traceloom_game> $<TARGET_FILE_DIR:traceloom_game>
                COMMAND_EXPAND_LISTS VERBATIM)
        endif()
    endif()
endif()
