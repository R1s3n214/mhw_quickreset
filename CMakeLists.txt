cmake_minimum_required(VERSION 3.20)
project(mhw_quickreset CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreadedDLL)

add_library(QuickReset SHARED
        src/dllmain.cc
        src/config.cc
        src/game_functions.cc
        src/game_image.cc
        src/hooks.cc
        src/input.cc
        src/mhw_game.cc
        src/singletons.cc)
target_include_directories(QuickReset PRIVATE deps)

if (WIN32)
    if (NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR "loader.lib: MSVC x64 C++ library, MSVC x64 toolchains required")
    endif ()

    target_compile_options(QuickReset PRIVATE /utf-8 /W4)
    target_link_libraries(QuickReset PRIVATE
            ${CMAKE_SOURCE_DIR}/deps/loader/loader.lib
            ${CMAKE_SOURCE_DIR}/deps/minhook/libMinHook.x64.lib
            user32)
else ()
    # DLL only compiles on windows. Keep this for IDE hint
    set_target_properties(QuickReset PROPERTIES EXCLUDE_FROM_ALL ON)

    enable_testing()
    add_executable(tests tests/tests.cc)
    target_include_directories(tests PRIVATE src)
    target_compile_options(tests PRIVATE -Wall -Wextra)
    add_test(NAME tests COMMAND tests)
endif ()
