cmake_minimum_required(VERSION 3.14)

project(pnmstream VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(pnmstream)

target_include_directories(pnmstream
PUBLIC
    include
)

add_subdirectory(src)

if(PROJECT_IS_TOP_LEVEL)
    add_subdirectory(examples)
    add_subdirectory(rtiow)

    option(PNMSTREAM_BUILD_TESTS "Build unit tests" ON)
    if(PNMSTREAM_BUILD_TESTS)
        enable_testing()
        add_subdirectory(tests)
    endif()
endif()
