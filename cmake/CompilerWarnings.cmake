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

    # Apply runtime deployment to executable targets as part of the common
    # target setup, including the game, integration tests and benchmarks.
    tle_copy_mingw_runtime(${target_name})
endfunction()


# MinGW executables depend on GCC runtime DLLs which are not represented by
# CMake's TARGET_RUNTIME_DLLS generator expression. Copy those DLLs beside
# every executable so tests and packaged builds can run outside the toolchain.
function(tle_copy_mingw_runtime target_name)
    if(NOT MINGW OR NOT TARGET ${target_name})
        return()
    endif()

    get_target_property(target_type ${target_name} TYPE)
    if(NOT target_type STREQUAL "EXECUTABLE")
        return()
    endif()

    foreach(runtime_name IN ITEMS
            libstdc++-6.dll
            libgcc_s_seh-1.dll
            libgcc_s_dw2-1.dll
            libgcc_s_sjlj-1.dll
            libwinpthread-1.dll)
        execute_process(
            COMMAND "${CMAKE_CXX_COMPILER}" "-print-file-name=${runtime_name}"
            OUTPUT_VARIABLE runtime_path
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
        )
        if(EXISTS "${runtime_path}")
            add_custom_command(TARGET ${target_name} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${runtime_path}" "$<TARGET_FILE_DIR:${target_name}>"
                VERBATIM
            )
        endif()
    endforeach()
endfunction()
