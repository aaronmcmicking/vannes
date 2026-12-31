cmake_minimum_required(VERSION 3.23)

# build/generate compile_commands.json for LSPs
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(vannes LANGUAGES CXX)


###############
# Command line options
###############
option(SANITIZE "Build with AddressSanitizer" OFF)

###############
# Shared project options
###############

add_library(project_options INTERFACE)

target_compile_features(project_options INTERFACE cxx_std_20)

target_compile_options(project_options INTERFACE
    -O0
    -ggdb
    -Wall
    -Wextra
    -Werror
    -Wno-overflow
    -Wno-format-security
)

if(SANITIZE)
target_compile_options(project_options INTERFACE -fsanitize)
endif()


###############
# glob sources 
###############
file(GLOB all_src
        "${PROJECT_SOURCE_DIR}/src/*.cpp"
        "${PROJECT_SOURCE_DIR}/src/common/*.cpp"
        "${PROJECT_SOURCE_DIR}/src/mappers/*.cpp"
)


###############
# vannes
###############

find_package(SDL3 REQUIRED CONFIG REQUIRED COMPONENTS SDL3)

# fetch arg parser lyra.h
include(FetchContent)

FetchContent_Declare(
    lyra
    URL https://raw.githubusercontent.com/bfgroup/Lyra/refs/tags/1.8.0/data/single_include/lyra/lyra.hpp
    URL_HASH SHA256=be6976bf74431a6e561dc4b4d4d5339570b7dd2bfe31554c3a5e134282dbf2d4
    DOWNLOAD_NO_EXTRACT TRUE
)

FetchContent_MakeAvailable(lyra)

add_library(lyra INTERFACE)
target_include_directories(lyra INTERFACE
    ${lyra_SOURCE_DIR}
)

# main program
add_executable(vannes 
    main.cpp
    ${all_src}
)

target_include_directories(vannes
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

set_property(TARGET vannes PROPERTY CXX_STANDARD 20)

target_link_libraries(vannes 
    PRIVATE
        project_options
        lyra
        SDL3::SDL3

        -lraylib
        -lGL
        -lm
        -lpthread
        -ldl
        -lrt
        -lX11
)

###############
# testemu - small testing program for development, probably will remove eventually
###############
add_executable(testemu 
    testemu.cpp
    ${all_src}
)

target_include_directories(testemu
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

set_property(TARGET testemu PROPERTY CXX_STANDARD 20)

target_link_libraries(testemu 
    PRIVATE
        project_options
        SDL3::SDL3

        -lraylib
        -lGL
        -lm
        -lpthread
        -ldl
        -lrt
        -lX11
)

###############
# tests 
###############

###############
# nestest - CPU testing ROM developed by kevtris
###############
add_executable(nestest
    nestest.cpp
    ${all_src}
)

target_include_directories(nestest
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

set_property(TARGET nestest PROPERTY CXX_STANDARD 20)

target_link_libraries(nestest
    PRIVATE
        project_options
        SDL3::SDL3

        -lraylib
        -lGL
        -lm
        -lpthread
        -ldl
        -lrt
        -lX11
)

## Unit Tests

# fetch doctest.h
include(FetchContent)

FetchContent_Declare(
    doctest
    URL https://raw.githubusercontent.com/doctest/doctest/v2.5.3/doctest/doctest.h
    URL_HASH SHA256=cfd518a3ef90f67e1f3ba514df23fb3627437de1a2feeba78cf5062a40021421
    DOWNLOAD_NO_EXTRACT TRUE
)

FetchContent_MakeAvailable(doctest)

add_library(doctest INTERFACE)
target_include_directories(doctest INTERFACE
    ${doctest_SOURCE_DIR}
)

# tests
add_executable(tests
    tests/test_main.cpp
    ${all_src}
)

target_include_directories(tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_directories(tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

set_property(TARGET tests PROPERTY CXX_STANDARD 20)

target_link_libraries(tests 
    PRIVATE
        project_options
        doctest
        SDL3::SDL3

        -lraylib
        -lGL
        -lm
        -lpthread
        -ldl
        -lrt
        -lX11
)
