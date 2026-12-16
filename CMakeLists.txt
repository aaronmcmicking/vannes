cmake_minimum_required(VERSION 3.23)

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
# libvannes
###############

add_library(libvannes)

file(GLOB all_src
        "${PROJECT_SOURCE_DIR}/core/*.cpp"
        "${PROJECT_SOURCE_DIR}/cartridge/*.cpp"
        "${PROJECT_SOURCE_DIR}/controllers/*.cpp"
        "${PROJECT_SOURCE_DIR}/mappers/*.cpp"
        "${PROJECT_SOURCE_DIR}/common/*.cpp"
)

file(GLOB all_headers
        "${PROJECT_SOURCE_DIR}/core/include/*.hpp"
        "${PROJECT_SOURCE_DIR}/cartridge/*.hpp"
        "${PROJECT_SOURCE_DIR}/controllers/*.hpp"
        "${PROJECT_SOURCE_DIR}/mappers/*.hpp"
        "${PROJECT_SOURCE_DIR}/common/*.hpp"
)

target_sources(libvannes
    PRIVATE
        ${all_src}

    PUBLIC
    FILE_SET libvannes_headers 
    TYPE HEADERS
    BASE_DIRS
        ${PROJECT_SOURCE_DIR}
    FILES
        ${all_headers}
)

target_link_libraries(libvannes PRIVATE project_options)

###############
# vannes
###############
add_executable(vannes vannes.cpp)

set_property(TARGET vannes PROPERTY CXX_STANDARD 20)

target_compile_options(vannes PRIVATE 
    #project_options
)

target_link_libraries(vannes 
    PRIVATE
        project_options
        libvannes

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
add_executable(testemu testemu.cpp)

set_property(TARGET testemu PROPERTY CXX_STANDARD 20)

target_compile_options(testemu PRIVATE 
    #project_options
)

target_link_libraries(testemu 
    PRIVATE
        project_options
        libvannes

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
)

set_property(TARGET tests PROPERTY CXX_STANDARD 20)

target_link_libraries(tests 
    PRIVATE
        project_options
        doctest
        libvannes

        -lm
        -lpthread
        -ldl
)
