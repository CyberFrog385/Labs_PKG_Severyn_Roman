cmake_minimum_required(VERSION 3.15)
project(Laba6 CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

set(FLTK_BUILD_TEST OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_FLUID OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_FLTK_OPTIONS OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_FORMS OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_GL OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_HTML_DOCS OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_PDF_DOCS OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_FLUID_DOCS OFF CACHE BOOL "" FORCE)

if(APPLE)
    set(FLTK_BACKEND_X11 OFF CACHE BOOL "" FORCE)
endif()

add_subdirectory(
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/fltk-1.4.5"
        "${CMAKE_CURRENT_BINARY_DIR}/third_party/fltk-1.4.5"
        EXCLUDE_FROM_ALL
)

find_package(Threads REQUIRED)

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/res/texture.bmp")

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/res/texture.bmp")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/res")
    configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/res/texture.bmp"
            "${CMAKE_CURRENT_BINARY_DIR}/res/texture.bmp"
            COPYONLY
    )
endif()

add_library(laba6_core STATIC
        src/core/Mat4.cpp
        src/core/Random.cpp
        src/core/Mesh.cpp
        src/core/DetailGenerator.cpp
        src/core/Camera.cpp
        src/core/LetterGenerator.cpp
        src/core/Rasterizer.cpp
        src/core/Scene3D.cpp
        src/core/texture.cpp
        src/core/texture.h
)

target_include_directories(laba6_core PUBLIC src)
target_link_libraries(laba6_core PUBLIC Threads::Threads)

if(MSVC)
    target_compile_options(laba6_core PRIVATE /utf-8 /W3)
else()
    target_compile_options(laba6_core PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    target_compile_definitions(laba6_core PUBLIC _WIN32_WINNT=0x0501 WINVER=0x0501)
endif()

add_executable(Laba6
        src/main.cpp
        src/ui/MainWindow.cpp
        src/ui/ViewCanvas.cpp
        src/ui/InfoPanel.cpp
)

target_link_libraries(Laba6 PRIVATE laba6_core fltk_images)

if(MSVC)
    target_compile_options(Laba6 PRIVATE /utf-8 /W3)
else()
    target_compile_options(Laba6 PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    target_compile_definitions(Laba6 PRIVATE _WIN32_WINNT=0x0501 WINVER=0x0501)
    target_link_options(Laba6 PRIVATE -mwindows -static -static-libgcc -static-libstdc++)
endif()

add_executable(Laba6Bench
        src/bench_main.cpp
)

target_link_libraries(Laba6Bench PRIVATE laba6_core)

if(MSVC)
    target_compile_options(Laba6Bench PRIVATE /utf-8 /W3)
else()
    target_compile_options(Laba6Bench PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    target_compile_definitions(Laba6Bench PRIVATE _WIN32_WINNT=0x0501 WINVER=0x0501)
    target_link_options(Laba6Bench PRIVATE -static -static-libgcc -static-libstdc++)
endif()
