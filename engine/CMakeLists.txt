add_subdirectory(core)
add_subdirectory(simulation)
add_subdirectory(recording)

if(TLE_BUILD_GAME)
    add_subdirectory(platform)
endif()
