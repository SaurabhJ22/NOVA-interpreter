cmake_minimum_required(VERSION 3.16)
project(Nova VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED YES)
set(CMAKE_CXX_EXTENSIONS NO)
add_compile_options(-Wall -Wextra -Wpedantic)

add_library(nova_core src/lexer.cpp src/value.cpp src/parser.cpp src/interpreter.cpp src/environment.cpp)
target_include_directories(nova_core PUBLIC include)

add_executable(nova src/main.cpp)
target_link_libraries(nova PRIVATE nova_core)

enable_testing()
add_test(NAME startup COMMAND ${CMAKE_COMMAND}
    "-DNOVA=$<TARGET_FILE:nova>"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/startup.cmake")
set_tests_properties(startup PROPERTIES TIMEOUT 5)

add_executable(lexer_tests tests/unit/lexer_tests.cpp)
target_link_libraries(lexer_tests PRIVATE nova_core)
foreach(example IN ITEMS empty words punctuation operators numbers strings comments
                         positions declaration invalid_character invalid_escape
                         unfinished_string unfinished_comment incomplete_operator)
    add_test(NAME lexer_${example} COMMAND lexer_tests ${example})
    set_tests_properties(lexer_${example} PROPERTIES TIMEOUT 5)
endforeach()

foreach(component IN ITEMS value ast)
    add_executable(${component}_tests tests/unit/${component}_tests.cpp)
    target_link_libraries(${component}_tests PRIVATE nova_core)
    add_test(NAME ${component} COMMAND ${component}_tests)
    set_tests_properties(${component} PROPERTIES TIMEOUT 5)
endforeach()

add_executable(parser_tests tests/unit/parser_tests.cpp)
target_link_libraries(parser_tests PRIVATE nova_core)
foreach(example IN ITEMS arithmetic grouping unary logical comparison assignment
                         literals malformed targets positions limits)
    add_test(NAME parser_${example} COMMAND parser_tests ${example})
    set_tests_properties(parser_${example} PROPERTIES TIMEOUT 5)
endforeach()

add_executable(evaluation_tests tests/unit/evaluation_tests.cpp)
target_link_libraries(evaluation_tests PRIVATE nova_core)
foreach(example IN ITEMS arithmetic remainder ordering equality strings logic
                         short_circuit type_errors zero overflow positions)
    add_test(NAME evaluation_${example} COMMAND evaluation_tests ${example})
    set_tests_properties(evaluation_${example} PROPERTIES TIMEOUT 5)
endforeach()

add_executable(statement_tests tests/unit/statement_tests.cpp)
target_link_libraries(statement_tests PRIVATE nova_core)
foreach(example IN ITEMS printing reassignment shadowing lifetime parent_scope
                         undefined duplicate initializer recovery syntax limits)
    add_test(NAME statements_${example} COMMAND statement_tests ${example})
    set_tests_properties(statements_${example} PROPERTIES TIMEOUT 5)
endforeach()

foreach(example IN ITEMS branches nested_if loop nested_loops conditions malformed
                         for_counter for_continue while_control for_optional mixed_loops
                         for_scope invalid_control invalid_for
                         array_literals array_index array_write array_alias array_order
                         array_invalid array_failed_write array_cycles array_syntax array_depth
                         functions recursion call_errors depth return_loop
                         capture lexical first_class local_recursion boundary call_recovery closure_cleanup)
    add_test(NAME control_${example} COMMAND statement_tests ${example})
    set_tests_properties(control_${example} PROPERTIES TIMEOUT 5)
endforeach()

add_test(NAME fibonacci COMMAND statement_tests fibonacci
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/fibonacci.nova")
set_tests_properties(fibonacci PROPERTIES TIMEOUT 5)

foreach(scenario IN ITEMS help bad_option extra_args fibonacci missing_file invalid_file
                          runtime_file empty state multiline comments cancel recovery
                          unfinished unfinished_comment quit core_file core_repl
                          lexical_context syntax_context runtime_context crlf_context
                          eof_context recovery_scope loop_file loop_repl array_file array_repl factorial recursive_fibonacci closures closure_repl closure_error)
    add_test(NAME cli_${scenario} COMMAND ${CMAKE_COMMAND}
        "-DNOVA=$<TARGET_FILE:nova>" "-DCASE=${scenario}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/cli.cmake")
    set_tests_properties(cli_${scenario} PROPERTIES TIMEOUT 5)
endforeach()
