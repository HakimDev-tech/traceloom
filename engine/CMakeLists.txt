add_subdirectory(core)
add_subdirectory(simulation)

if(TLE_BUILD_GAME)
    add_subdirectory(platform)
endif()
