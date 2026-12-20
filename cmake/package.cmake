cmake_minimum_required(VERSION 3.20)
get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(build "${root}/build/package-${CMAKE_HOST_SYSTEM_NAME}")
file(MAKE_DIRECTORY "${build}")
function(run)
    execute_process(COMMAND ${ARGV} WORKING_DIRECTORY "${build}"
                    COMMAND_ERROR_IS_FATAL ANY)
endfunction()

run("${CMAKE_COMMAND}" -S "${root}" -B "${build}" -DCMAKE_BUILD_TYPE=Release
    "-DNOVA_STATIC_LINUX=${NOVA_STATIC_LINUX}")
run("${CMAKE_COMMAND}" --build . --config Release --parallel 3)
run("${CMAKE_CTEST_COMMAND}" -C Release --output-on-failure --no-tests=error)
run("${CMAKE_CPACK_COMMAND}" -C Release -B "${root}/build/packages")
