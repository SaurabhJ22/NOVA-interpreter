execute_process(COMMAND "${NOVA}" --version RESULT_VARIABLE status
    OUTPUT_VARIABLE actual ERROR_VARIABLE errors)
set(expected "Nova Programming Language\nVersion ${VERSION}\n")
if(NOT status STREQUAL "0" OR NOT actual STREQUAL expected OR NOT errors STREQUAL "")
    message(FATAL_ERROR "Exit ${status}\nExpected:\n${expected}Actual:\n${actual}Errors:\n${errors}")
endif()
