cmake_minimum_required(VERSION 3.15)
project(Laba4 CXX)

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

add_library(laba4_core STATIC
        src/core/VirtualGrid.cpp
        src/core/RasterEngine.cpp
        src/core/Benchmark.cpp
        src/core/PpmWriter.cpp
)

target_include_directories(laba4_core PUBLIC src)
target_link_libraries(laba4_core PUBLIC Threads::Threads)

if(MSVC)
    target_compile_options(laba4_core PRIVATE /utf-8 /W3)
else()
    target_compile_options(laba4_core PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    target_compile_definitions(laba4_core PUBLIC _WIN32_WINNT=0x0501 WINVER=0x0501)
endif()

add_executable(Laba4
        src/main.cpp
        src/ui/MainWindow.cpp
        src/ui/GridPainter.cpp
        src/ui/BenchmarkPanel.cpp
)

target_link_libraries(Laba4 PRIVATE laba4_core fltk)

if(MSVC)
    target_compile_options(Laba4 PRIVATE /utf-8 /W3)
else()
    target_compile_options(Laba4 PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    target_compile_definitions(Laba4 PRIVATE _WIN32_WINNT=0x0501 WINVER=0x0501)
    target_link_options(Laba4 PRIVATE -mwindows -static -static-libgcc -static-libstdc++)
endif()

add_executable(Laba4Bench
        src/bench_main.cpp
)

target_link_libraries(Laba4Bench PRIVATE laba4_core)

if(MSVC)
    target_compile_options(Laba4Bench PRIVATE /utf-8 /W3)
else()
    target_compile_options(Laba4Bench PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    target_compile_definitions(Laba4Bench PRIVATE _WIN32_WINNT=0x0501 WINVER=0x0501)
    target_link_options(Laba4Bench PRIVATE -static -static-libgcc -static-libstdc++)
endif()
