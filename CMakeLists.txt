cmake_minimum_required(VERSION 3.16)
project(ProjectWisp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(ZLIB REQUIRED)

add_library(wisp_core
    src/intervals.cpp
    src/gzip_io.cpp
    src/bed.cpp
    src/coverage.cpp
    src/process.cpp
    src/fetch.cpp
)
target_include_directories(wisp_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(wisp_core PUBLIC ZLIB::ZLIB)
function(wisp_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

wisp_warnings(wisp_core)

add_executable(coverage src/coverage_main.cpp)
target_link_libraries(coverage PRIVATE wisp_core)
wisp_warnings(coverage)

add_executable(fetch_data src/fetch_main.cpp)
target_link_libraries(fetch_data PRIVATE wisp_core)
wisp_warnings(fetch_data)

enable_testing()

add_executable(test_coverage tests/test_coverage.cpp)
target_link_libraries(test_coverage PRIVATE wisp_core)
wisp_warnings(test_coverage)
add_test(NAME coverage_parity COMMAND test_coverage $<TARGET_FILE:coverage> ${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/coverage)

add_executable(test_bed tests/test_bed.cpp)
target_link_libraries(test_bed PRIVATE wisp_core)
wisp_warnings(test_bed)
add_test(NAME bed_filter_sort COMMAND test_bed ${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/bed)
