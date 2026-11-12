cmake_minimum_required(VERSION 3.15)
project(Laba5 CXX)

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

add_library(clipping_core STATIC
        src/core/Geometry.cpp
        src/core/ClipAlgorithms.cpp
        src/core/PolygonClipper.cpp
        src/core/SpatialIndex.cpp
        src/core/Scene.cpp
        src/core/SceneIO.cpp
        src/core/Benchmark.cpp
)

target_include_directories(clipping_core PUBLIC src)
target_link_libraries(clipping_core PUBLIC Threads::Threads)

if(MSVC)
    target_compile_options(clipping_core PRIVATE /utf-8 /W3)
else()
    target_compile_options(clipping_core PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    target_compile_definitions(clipping_core PUBLIC _WIN32_WINNT=0x0501 WINVER=0x0501)
endif()

add_executable(Laba5
        src/main.cpp
        src/ui/MainWindow.cpp
        src/ui/CanvasView.cpp
        src/ui/BenchmarkPanel.cpp
        src/ui/PrimitiveDialog.cpp
)

target_link_libraries(Laba5 PRIVATE clipping_core fltk fltk_images)

if(MSVC)
    target_compile_options(Laba5 PRIVATE /utf-8 /W3)
else()
    target_compile_options(Laba5 PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    target_compile_definitions(Laba5 PRIVATE _WIN32_WINNT=0x0501 WINVER=0x0501)
    target_link_options(Laba5 PRIVATE -mwindows -static -static-libgcc -static-libstdc++)
endif()

add_executable(Laba5Bench
        src/bench_main.cpp
)

target_link_libraries(Laba5Bench PRIVATE clipping_core)

if(MSVC)
    target_compile_options(Laba5Bench PRIVATE /utf-8 /W3)
else()
    target_compile_options(Laba5Bench PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    target_compile_definitions(Laba5Bench PRIVATE _WIN32_WINNT=0x0501 WINVER=0x0501)
    target_link_options(Laba5Bench PRIVATE -static -static-libgcc -static-libstdc++)
endif()
