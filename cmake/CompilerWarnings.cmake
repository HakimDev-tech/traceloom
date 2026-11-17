function(tle_enable_warnings target_name)
    if(NOT TARGET ${target_name})
        message(FATAL_ERROR "tle_enable_warnings: target '${target_name}' does not exist")
    endif()

    if(MSVC)
        target_compile_options(${target_name} PRIVATE
            /W4
            /permissive-
            /Zc:__cplusplus
            /utf-8
        )
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        target_compile_options(${target_name} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wsign-conversion
            -Wshadow
            -Wnon-virtual-dtor
            -Wold-style-cast
            -Woverloaded-virtual
            -Wnull-dereference
            -Wdouble-promotion
            -Wformat=2
        )
    else()
        message(WARNING "No project warning profile is defined for ${CMAKE_CXX_COMPILER_ID}")
    endif()
endfunction()
