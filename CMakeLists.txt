cmake_minimum_required(VERSION 3.16)
project(Nova VERSION 0.1.0 LANGUAGES CXX)

add_executable(nova src/main.cpp)
set_target_properties(nova PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
target_compile_options(nova PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_test(NAME startup COMMAND ${CMAKE_COMMAND}
    "-DNOVA=$<TARGET_FILE:nova>"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/startup.cmake")
set_tests_properties(startup PROPERTIES TIMEOUT 5)
