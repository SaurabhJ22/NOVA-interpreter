cmake_minimum_required(VERSION 3.16)
project(Nova VERSION 0.1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED YES)
set(CMAKE_CXX_EXTENSIONS NO)
if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    add_link_options(/STACK:8388608)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

include(CheckCXXSourceCompiles)
check_cxx_source_compiles([=[
    #include <charconv>
    int main() {
        double n = 0.25;
        char text[64];
        auto result = std::to_chars(text, text + 64, n, std::chars_format::general);
        std::from_chars(text, result.ptr, n, std::chars_format::general);
    }
]=] NOVA_HAS_FLOAT_CHARCONV)
option(NOVA_PORTABLE_NUMBERS "Use the classic-locale C++ stream implementation" OFF)
option(NOVA_STATIC_LINUX "Link the Linux executable statically" OFF)

add_library(nova_core STATIC
    src/numbers.cpp
    src/lexer.cpp
    src/parser.cpp
    src/value.cpp
    src/interpreter.cpp
    src/environment.cpp
    src/builtins.cpp
)
target_include_directories(nova_core PUBLIC include)
if(NOVA_HAS_FLOAT_CHARCONV AND NOT NOVA_PORTABLE_NUMBERS)
    target_compile_definitions(nova_core PRIVATE NOVA_FLOAT_CHARCONV)
endif()

add_executable(nova src/main.cpp)
target_link_libraries(nova PRIVATE nova_core)
target_compile_definitions(nova PRIVATE NOVA_VERSION="${PROJECT_VERSION}")

if(MINGW)
    target_link_options(nova PRIVATE -municode -static -Wl,--stack,8388608)
elseif(NOVA_STATIC_LINUX AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_options(nova PRIVATE -static)
endif()

install(TARGETS nova RUNTIME DESTINATION bin)
install(DIRECTORY examples/ DESTINATION examples FILES_MATCHING PATTERN "*.nova")
install(FILES docs/DEMO.md docs/LANGUAGE_SPEC.md docs/ARCHITECTURE.md DESTINATION docs)
install(FILES START_HERE.md DESTINATION .)

set(CPACK_PACKAGE_NAME "Nova")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(package_arch "${CMAKE_SYSTEM_PROCESSOR}")
if(WIN32)
    set(CPACK_GENERATOR ZIP)
    set(package_os windows)
    if(CMAKE_VS_PLATFORM_NAME)
        set(package_arch "${CMAKE_VS_PLATFORM_NAME}")
    endif()
elseif(APPLE)
    set(CPACK_GENERATOR TGZ)
    set(package_os macos)
    if(CMAKE_OSX_ARCHITECTURES)
        string(REPLACE ";" "-" package_arch "${CMAKE_OSX_ARCHITECTURES}")
    endif()
else()
    set(CPACK_GENERATOR TGZ)
    set(package_os linux)
endif()
set(CPACK_PACKAGE_FILE_NAME "Nova-${PROJECT_VERSION}-${package_os}-${package_arch}")
set(CPACK_PACKAGE_CHECKSUM SHA256)
include(CPack)

enable_testing()
add_test(NAME startup COMMAND ${CMAKE_COMMAND}
    "-DNOVA=$<TARGET_FILE:nova>" "-DVERSION=${PROJECT_VERSION}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/startup.cmake")
set_tests_properties(startup PROPERTIES TIMEOUT 5)

foreach(component IN ITEMS lexer parser evaluation statement builtin value ast)
    add_executable(${component}_tests tests/unit/${component}_tests.cpp)
    target_link_libraries(${component}_tests PRIVATE nova_core)
endforeach()

function(nova_test name)
    add_test(NAME ${name} COMMAND ${ARGN})
    set_tests_properties(${name} PROPERTIES TIMEOUT 5)
endfunction()

function(nova_cases prefix target)
    foreach(example IN LISTS ARGN)
        nova_test(${prefix}_${example} ${target} ${example})
    endforeach()
endfunction()

nova_test(value value_tests)
nova_test(ast ast_tests)
nova_cases(lexer lexer_tests
    empty words punctuation operators numbers strings comments
    positions declaration invalid_character invalid_escape
    unfinished_string unfinished_comment incomplete_operator)
nova_cases(parser parser_tests
    arithmetic grouping unary logical comparison assignment
    literals malformed targets positions limits)
nova_cases(evaluation evaluation_tests
    arithmetic remainder ordering equality strings logic
    short_circuit type_errors zero overflow positions)
nova_cases(statements statement_tests
    printing reassignment shadowing lifetime parent_scope
    undefined duplicate initializer recovery syntax limits)
nova_cases(control statement_tests
    branches nested_if loop nested_loops conditions malformed
    for_counter for_continue while_control for_optional mixed_loops
    for_scope invalid_control invalid_for
    array_literals array_index array_write array_alias array_order
    array_invalid array_failed_write array_cycles array_syntax array_depth
    functions recursion call_errors depth return_loop
    capture lexical first_class local_recursion boundary call_recovery closure_cleanup)
nova_cases(builtin builtin_tests
    types conversions invalid_conversions arrays invalid_arrays
    math domains arity callable)

add_test(NAME fibonacci COMMAND statement_tests fibonacci
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/fibonacci.nova")
set_tests_properties(fibonacci PROPERTIES TIMEOUT 5)

foreach(scenario IN ITEMS help bad_option extra_args fibonacci missing_file invalid_file
                          runtime_file empty state multiline comments cancel recovery
                          unfinished unfinished_comment quit core_file core_repl
                          lexical_context syntax_context runtime_context crlf_context
                          eof_context recovery_scope loop_file loop_repl array_file array_repl
                          factorial recursive_fibonacci closures closure_repl closure_error
                          hello calculator input_line input_eof input_repl portable_path)
    add_test(NAME cli_${scenario} COMMAND ${CMAKE_COMMAND}
        "-DNOVA=$<TARGET_FILE:nova>" "-DCASE=${scenario}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/cli.cmake")
    set_tests_properties(cli_${scenario} PROPERTIES TIMEOUT 5)
endforeach()
