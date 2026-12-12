# MG-2769: GCC and Clang warnings in the core library are errors when MIDIGENESIS_CORE_WARNINGS_AS_ERRORS is ON
# (specs/2769-*/contracts/order-and-receipts.md, build.core_warnings_fatal).
#   cmake -DSOURCE=<repo> -DWORK=<dir> -DCXX=<C++ compiler> [-DMAKE_PROGRAM=<ninja>] [-DGENERATOR=<generator>]
#         -P core_warnings_fatal_test.cmake
# A planted project in WORK uses the real flag functions of cmake/MidiGenesisCompilerFlags.cmake:
#   planted_clean   no warning, plus an initializer that leaves a later member to its default: must build (GCC, Clang);
#   planted_unused  an unused function: must fail with the option ON, naming the file, and build with it OFF (GCC, Clang).
# With MSVC the same source fails in both cases by /WX, which the option does not touch.
# Prints `SKIPPED: ...` (never a pass) when Ninja or the compiler is unavailable. Everything is written under WORK.
cmake_minimum_required(VERSION 3.25)
foreach(v SOURCE WORK CXX)
    if(NOT ${v})
        message(FATAL_ERROR "core_warnings_fatal: ${v} is required")
    endif()
endforeach()
file(TO_CMAKE_PATH "${SOURCE}" SOURCE)
file(TO_CMAKE_PATH "${WORK}" WORK)
# As in oracle_warnings_test.cmake: a recorded tool path may not exist on a CI test shard; then use PATH.
foreach(_tool_var CXX MAKE_PROGRAM)
    if(${_tool_var} AND NOT EXISTS "${${_tool_var}}")
        get_filename_component(_tool_name "${${_tool_var}}" NAME)
        find_program(_tool_path NAMES "${_tool_name}" NO_CACHE)
        if(_tool_path)
            message("-- core_warnings_fatal: ${_tool_var} ${${_tool_var}} does not exist here; using ${_tool_path} from PATH")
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
    message("SKIPPED: no ninja (the planted project uses the Ninja generator)")
    return()
endif()

file(REMOVE_RECURSE "${WORK}")
set(src "${WORK}/src")
file(MAKE_DIRECTORY "${src}")
file(WRITE "${src}/planted_clean.cpp" "struct Planted {
    int first;
    int second = 2;
};
int plantedSum();
int plantedSum() {
    const Planted p = {1};
    return p.first + p.second;
}
")
file(WRITE "${src}/planted_unused.cpp" "static int plantedUnused() { return 1; }\n")
file(WRITE "${src}/CMakeLists.txt" "cmake_minimum_required(VERSION 3.25)
project(planted_core LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
option(MIDIGENESIS_CORE_WARNINGS_AS_ERRORS \"planted\" OFF)
# As the Linux presets: the general option is off, so only the core option can make a warning fatal.
if(NOT MSVC)
    set(MIDIGENESIS_WARNINGS_AS_ERRORS OFF)
else()
    set(MIDIGENESIS_WARNINGS_AS_ERRORS ON)
endif()
include(\"${SOURCE}/cmake/MidiGenesisCompilerFlags.cmake\")
foreach(name planted_clean planted_unused)
    add_library(\${name} OBJECT \${name}.cpp)
    mg_apply_flags(\${name})
    mg_core_warnings_fatal(\${name})
endforeach()
if(MSVC)
    message(STATUS \"planted compiler: MSVC\")
endif()
")

set(fails 0)
function(expect_build option target want)
    execute_process(COMMAND "${ninja}" -C "${WORK}/build_${option}" ${target}
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    set(bad "")
    if(want STREQUAL "builds" AND NOT rc EQUAL 0)
        set(bad "did not build (${rc}): ${out}${err}")
    elseif(want STREQUAL "fails" AND rc EQUAL 0)
        set(bad "built, so its warning is not an error")
    elseif(want STREQUAL "fails" AND NOT "${out}${err}" MATCHES "${target}\\.cpp.*(C4505|C5245|unused-function|defined but not used)")
        set(bad "failed for another reason (${rc}): ${out}${err}")
    endif()
    if(bad)
        message("core_warnings_fatal: FAIL option ${option}, ${target}.cpp ${bad}")
        math(EXPR n "${fails} + 1")
        set(fails ${n} PARENT_SCOPE)
    else()
        message("core_warnings_fatal: option ${option}, ${target}.cpp ${want} as expected")
    endif()
endfunction()

foreach(option ON OFF)
    execute_process(COMMAND "${CMAKE_COMMAND}" -S "${src}" -B "${WORK}/build_${option}" -G Ninja "-DCMAKE_MAKE_PROGRAM=${ninja}"
                            "-DCMAKE_CXX_COMPILER=${CXX}" -DCMAKE_BUILD_TYPE=Release
                            "-DMIDIGENESIS_CORE_WARNINGS_AS_ERRORS=${option}"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        if("${out}${err}" MATCHES "No CMAKE_CXX_COMPILER could be found|is not able to compile a simple test program")
            message("SKIPPED: no compiler (${CXX})")
            return()
        endif()
        message(FATAL_ERROR "core_warnings_fatal: planted project configure failed (${rc}): ${out}${err}")
    endif()
    expect_build(${option} planted_clean builds)
    if(option STREQUAL "ON" OR out MATCHES "planted compiler: MSVC")
        expect_build(${option} planted_unused fails)
    else()
        expect_build(${option} planted_unused builds)
    endif()
endforeach()

if(fails GREATER 0)
    message(FATAL_ERROR "core_warnings_fatal: ${fails} failure(s)")
endif()
file(REMOVE_RECURSE "${WORK}")
message("core_warnings_fatal: OK")
