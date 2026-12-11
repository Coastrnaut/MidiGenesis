# MG-1013 (Round 8 F27-C, R8F27-AC02): independent oracle programs compile with the project warning level and warnings
# as errors, without any product link (specs/1013-mg-1013-tools-tests-research-tools-build/contracts/build-options.md,
# build.oracle_warnings).
#   cmake -DSOURCE=<repo> -DWORK=<dir> -DCXX=<C++ compiler> [-DMAKE_PROGRAM=<ninja>] [-DGENERATOR=<generator>]
#         -P oracle_warnings_test.cmake
# A planted project in WORK includes cmake/MidiGenesisOracles.cmake (the real oracle function) and declares:
#   oracle_clean        clean source: must build; its link closure names no product library;
#   oracle_warn         an unused local variable: must FAIL to build with warnings as errors, naming the warning;
#   oracle_linked       links a planted library named mg_core: cmake/OracleIndependence.cmake must refuse the list.
# Prints `SKIPPED: ...` (never a pass) when Ninja or the compiler is unavailable. Everything is written under WORK.
cmake_minimum_required(VERSION 3.25)
foreach(v SOURCE WORK CXX)
    if(NOT ${v})
        message(FATAL_ERROR "oracle_warnings: ${v} is required")
    endif()
endforeach()
file(TO_CMAKE_PATH "${SOURCE}" SOURCE)
file(TO_CMAKE_PATH "${WORK}" WORK)
# A tool path recorded in the build tree may not exist where the tests run (CI test shards run on another runner
# image than the build job, with another Visual Studio): take the same program name from PATH instead.
foreach(_tool_var CXX MAKE_PROGRAM)
    if(${_tool_var} AND NOT EXISTS "${${_tool_var}}")
        get_filename_component(_tool_name "${${_tool_var}}" NAME)
        find_program(_tool_path NAMES "${_tool_name}" NO_CACHE)
        if(_tool_path)
            message("-- oracle_warnings: ${_tool_var} ${${_tool_var}} does not exist here; using ${_tool_path} from PATH")
            set(${_tool_var} "${_tool_path}")
        endif()
        unset(_tool_path)
    endif()
endforeach()
set(ninja "")
if(GENERATOR MATCHES "Ninja" AND MAKE_PROGRAM)
    set(ninja "${MAKE_PROGRAM}")
else()
    find_program(ninja_found NAMES ninja ninja-build)
    if(ninja_found)
        set(ninja "${ninja_found}")
    endif()
endif()
if(NOT ninja)
    message("SKIPPED: no ninja (the planted oracle project uses the Ninja generator)")
    return()
endif()

set(fails 0)
file(REMOVE_RECURSE "${WORK}")
set(src "${WORK}/src")
file(MAKE_DIRECTORY "${src}")
file(WRITE "${src}/clean.cpp" "int main() { return 0; }\n")
file(WRITE "${src}/warn.cpp" "int main() {\n    int planted_unused = 1;\n    return 0;\n}\n")
file(WRITE "${src}/linked.cpp" "int main() { return 0; }\n")
file(WRITE "${src}/fake_core.cpp" "int planted_product_function() { return 1; }\n")
file(WRITE "${src}/CMakeLists.txt" "cmake_minimum_required(VERSION 3.25)
project(planted_oracles LANGUAGES CXX)
option(MIDIGENESIS_WARNINGS_AS_ERRORS \"planted\" ON)
list(APPEND CMAKE_MODULE_PATH \"${SOURCE}/cmake\")
include(MidiGenesisOracles)
mg_add_oracle_target(oracle_clean SOURCES clean.cpp)
mg_add_oracle_target(oracle_warn SOURCES warn.cpp EXCLUDE_FROM_ALL)
add_library(mg_core STATIC fake_core.cpp)
mg_add_oracle_target(oracle_linked SOURCES linked.cpp LIST planted_linked EXCLUDE_FROM_ALL)
target_link_libraries(oracle_linked PRIVATE mg_core)
")
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${src}" -B "${WORK}/build" -G Ninja "-DCMAKE_MAKE_PROGRAM=${ninja}"
                        "-DCMAKE_CXX_COMPILER=${CXX}" -DCMAKE_BUILD_TYPE=Release
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    if("${out}${err}" MATCHES "No CMAKE_CXX_COMPILER could be found|is not able to compile a simple test program")
        message("SKIPPED: no compiler (${CXX})")
        return()
    endif()
    message(FATAL_ERROR "oracle_warnings: planted project configure failed (${rc}): ${out}${err}")
endif()

# clean oracle builds
execute_process(COMMAND "${ninja}" -C "${WORK}/build" oracle_clean RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message("oracle_warnings: FAIL the clean planted oracle did not build (${rc}): ${out}${err}")
    math(EXPR fails "${fails} + 1")
else()
    message("oracle_warnings: clean oracle builds")
endif()

# warning oracle must fail with the warning named (MSVC C4189, GCC/Clang -Wunused-variable)
execute_process(COMMAND "${ninja}" -C "${WORK}/build" oracle_warn RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(rc EQUAL 0)
    message("oracle_warnings: FAIL the planted oracle with an unused variable built; oracle warnings are not errors")
    math(EXPR fails "${fails} + 1")
elseif(NOT "${out}${err}" MATCHES "C4189|Wunused-variable|unused variable")
    message("oracle_warnings: FAIL the planted oracle failed for another reason (${rc}): ${out}${err}")
    math(EXPR fails "${fails} + 1")
else()
    message("oracle_warnings: planted unused variable refused as an error")
endif()

# independence: the clean list passes, the planted product link is refused
execute_process(COMMAND "${CMAKE_COMMAND}" "-DLIST=${WORK}/build/oracles/oracles.targets" "-DROOT=${SOURCE}"
                        -P "${SOURCE}/cmake/OracleIndependence.cmake"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message("oracle_warnings: FAIL the clean oracle list was refused (${rc}): ${out}${err}")
    math(EXPR fails "${fails} + 1")
else()
    message("oracle_warnings: clean oracle list independent")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" "-DLIST=${WORK}/build/oracles/planted_linked.targets" "-DROOT=${SOURCE}"
                        -P "${SOURCE}/cmake/OracleIndependence.cmake"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(rc EQUAL 0 OR NOT "${out}${err}" MATCHES "mg_core")
    message("oracle_warnings: FAIL the planted product link was not refused (${rc}): ${out}${err}")
    math(EXPR fails "${fails} + 1")
else()
    message("oracle_warnings: planted product link refused")
endif()

if(fails GREATER 0)
    message(FATAL_ERROR "oracle_warnings: ${fails} failure(s)")
endif()
file(REMOVE_RECURSE "${WORK}")
message("oracle_warnings: OK")
