# MG-967 evidence runner: plants the inputs of one converted file into WORK (never into the tree), then runs the
# MG-966 mutation driver on evidence/<STEM>.mutation-cases.txt and writes evidence/<STEM>.mutation-log.txt.
#   cmake -DSTEM=<stem> -DROOT=<repo root> -DBIN=<tests build dir> -DPYTHON=<python> -DWORK=<scratch dir>
#         [-DCORE_TESTS=<mg_core_tests>] [-DQT_TESTS=<mg_qt_tests>] -P specs/967-.../evidence/mutation-run.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v STEM ROOT WORK PYTHON)
    if(NOT ${_v})
        message(FATAL_ERROR "mutation-run: pass -D${_v}=")
    endif()
endforeach()
set(EVIDENCE "${CMAKE_CURRENT_LIST_DIR}")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# A minimal planted repository root for the timeline scan.
function(plant_timeline_root name)
    set(_r "${WORK}/${name}")
    file(WRITE "${_r}/src/CMakeLists.txt" "set(MG_CORE_MODULES core midi timeline arrange)\n")
    file(WRITE "${_r}/include/midigenesis/timeline/ok.h" "// planted\n#pragma once\n#include <vector>\n")
    file(WRITE "${_r}/src/timeline/ok.cpp" "// planted\n#include \"midigenesis/timeline/ok.h\"\nint ok() { return 0; }\n")
endfunction()

if(STEM STREQUAL "timeline_readonly_check")
    foreach(_n clean include call def modules comment)
        plant_timeline_root(${_n})
    endforeach()
    file(WRITE "${WORK}/include/include/midigenesis/timeline/bad.h" "#pragma once\n#include <QWidget>\n")
    file(WRITE "${WORK}/call/src/timeline/bad.cpp" "#include <cstdio>\nvoid w() { FILE* f = fopen(\"x\", \"w\"); (void)f; }\n")
    file(WRITE "${WORK}/def/include/midigenesis/timeline/bad.h" "#pragma once\nJson toJson(const Timeline& t);\n")
    file(WRITE "${WORK}/modules/src/CMakeLists.txt" "set(MG_CORE_MODULES core midi arrange)\n")
    file(WRITE "${WORK}/comment/src/timeline/c.cpp"
         "// a comment naming saveProject( and #include <QWidget> is ignored\nint c() { return 1; } // fopen( here too\n")
    file(WRITE "${WORK}/empty/src/CMakeLists.txt" "set(MG_CORE_MODULES core timeline)\n")
endif()

execute_process(COMMAND "${CMAKE_COMMAND}" -DMODE=run "-DCASES=${EVIDENCE}/${STEM}.mutation-cases.txt"
                        "-DLOG=${EVIDENCE}/${STEM}.mutation-log.txt" "-DWORK=${WORK}" "-DSRC=${ROOT}" "-DBIN=${BIN}"
                        "-DPYTHON=${PYTHON}" "-DCORE_TESTS=${CORE_TESTS}" "-DQT_TESTS=${QT_TESTS}" -DTIMEOUT=900
                        -P "${ROOT}/tests/harness/mutation_driver.cmake"
                RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "mutation-run ${STEM}: driver failed (${_rc})")
endif()
