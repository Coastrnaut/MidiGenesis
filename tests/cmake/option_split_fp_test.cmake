# MG-1013 (Round 8 F27-C, R8F27-AC06): the floating-point flag check (governance.r7_fp_flags,
# tests/governance/portability/fp_flags_test.cmake, run unchanged) also guards the new build blocks: the oracle warning helper
# (mg_apply_warning_flags), the tools/research-tools block of the top-level CMakeLists.txt and the MG-1012 repro block
# (specs/1013-mg-1013-tools-tests-research-tools-build/contracts/build-options.md, build.option_split_fp).
#   cmake -DSOURCE=<repo> -DWORK=<dir> -P option_split_fp_test.cmake
# Copies the files the FP check reads into WORK/tree, then plants one unsafe flag at a time (F1 fast-math in the
# warning helper, F2 /fp fast in the tools block, F3 fast-math in the repro block, F4 /fp fast in the research-tools
# block of tools/CMakeLists.txt); each planted tree must be refused
# with a defect naming the planted file, and the clean copy must pass. The flags are assembled from two pieces so this
# file itself carries no forbidden flag token. Nothing outside WORK is written.
cmake_minimum_required(VERSION 3.25)
foreach(v SOURCE WORK)
    if(NOT ${v})
        message(FATAL_ERROR "option_split_fp: ${v} is required")
    endif()
endforeach()
file(TO_CMAKE_PATH "${SOURCE}" SOURCE)
file(TO_CMAKE_PATH "${WORK}" WORK)
set(check "${SOURCE}/tests/governance/portability/fp_flags_test.cmake")
set(tree "${WORK}/tree")
file(REMOVE_RECURSE "${WORK}")

# The FP check's scan set: CMakePresets.json, CMakeLists.txt, cmake/*.cmake and every CMakeLists.txt or *.cmake under
# src/, tools/ and tests/ (its own file and this one excluded: they carry planted patterns by design).
set(files CMakePresets.json CMakeLists.txt)
file(GLOB top RELATIVE "${SOURCE}" "${SOURCE}/cmake/*.cmake")
list(APPEND files ${top})
foreach(dir src tools tests)
    file(GLOB_RECURSE sub RELATIVE "${SOURCE}" "${SOURCE}/${dir}/CMakeLists.txt" "${SOURCE}/${dir}/*.cmake")
    list(APPEND files ${sub})
endforeach()
list(REMOVE_ITEM files "tests/governance/portability/fp_flags_test.cmake" "tests/cmake/option_split_fp_test.cmake")
foreach(rel IN LISTS files)
    get_filename_component(d "${tree}/${rel}" DIRECTORY)
    file(MAKE_DIRECTORY "${d}")
    file(COPY_FILE "${SOURCE}/${rel}" "${tree}/${rel}")
endforeach()

set(fails 0)
# _run(<label> <out rc> <out text>)
function(_run label rc_var out_var)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DROOT=${tree}" "-DWORK=${WORK}/w-${label}" -P "${check}"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    set(${rc_var} "${rc}" PARENT_SCOPE)
    set(${out_var} "${o}${e}" PARENT_SCOPE)
endfunction()

_run(clean rc out)
if(NOT out MATCHES "r7_fp_flags: OK")
    message("option_split_fp: FAIL the clean copy was refused: ${out}")
    math(EXPR fails "${fails} + 1")
else()
    message("option_split_fp: clean copy accepted")
endif()

set(f1 "-ffast" "-math")
set(f2 "/fp:" "fast")
list(JOIN f1 "" f1)
list(JOIN f2 "" f2)
# label | file | anchor line (the planted line goes right after it) | flag
set(plants
    "F1|cmake/MidiGenesisCompilerFlags.cmake|        target_compile_options(\${target} PRIVATE -Wall -Wextra)|${f1}"
    "F2|CMakeLists.txt|    add_subdirectory(tools)|${f2}"
    "F3|cmake/MidiGenesisCompilerFlags.cmake|                                                     \"-ffile-prefix-map=\${CMAKE_BINARY_DIR}=build\")|${f1}"
    "F4|tools/CMakeLists.txt|    add_subdirectory(evidence)|${f2}")
foreach(p IN LISTS plants)
    string(REPLACE "|" ";" parts "${p}")
    list(GET parts 0 label)
    list(GET parts 1 rel)
    list(GET parts 2 anchor)
    list(GET parts 3 flag)
    file(READ "${tree}/${rel}" original)
    string(REPLACE "\r\n" "\n" text "${original}")
    string(FIND "${text}" "${anchor}\n" pos)
    if(pos EQUAL -1)
        message("option_split_fp: FAIL ${label}: anchor not found in ${rel}: ${anchor}")
        math(EXPR fails "${fails} + 1")
        continue()
    endif()
    string(REPLACE "${anchor}\n" "${anchor}\n        add_compile_options(${flag})\n" planted "${text}")
    file(WRITE "${tree}/${rel}" "${planted}")
    _run(${label} rc out)
    file(WRITE "${tree}/${rel}" "${original}")
    string(REPLACE "." "[.]" rel_rx "${rel}")
    if(out MATCHES "r7_fp_flags: OK" OR NOT out MATCHES "FAIL ${rel_rx}:[0-9]+: forbidden flag")
        message("option_split_fp: FAIL ${label}: the planted flag in ${rel} was not refused: ${out}")
        math(EXPR fails "${fails} + 1")
    else()
        message("option_split_fp: ${label} refused (${rel})")
    endif()
endforeach()

if(fails GREATER 0)
    message(FATAL_ERROR "option_split_fp: ${fails} failure(s)")
endif()
file(REMOVE_RECURSE "${WORK}")
message("option_split_fp: OK (4 planted refused, clean accepted)")
