add_executable(traceloom_game WIN32
    src/main.cpp
)

target_link_libraries(traceloom_game
    PRIVATE
        tle_platform
        tle_simulation
        SDL3::SDL3
)

target_compile_features(traceloom_game PRIVATE cxx_std_20)
set_target_properties(traceloom_game PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

include(${PROJECT_SOURCE_DIR}/cmake/CompilerWarnings.cmake)
tle_enable_warnings(traceloom_game)

if(WIN32)
    add_custom_command(TARGET traceloom_game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:traceloom_game>
            $<TARGET_FILE_DIR:traceloom_game>
        COMMAND_EXPAND_LISTS
        VERBATIM
    )
endif()
