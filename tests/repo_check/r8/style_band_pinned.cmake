# MG-1117 (F43-D3) governance.r8_style_band_pinned: `mg_repo_check style-band-sources` reads the C13, C15 and C16
# literature records only from the pinned copies in tests/fixtures/style-bands/literature/.
#  1. On the repository its output and exit equal the base output recorded before the change
#     (tests/repo_check/fixtures/style-band-sources/base-output.txt).
#  2. On a copy root that has no docs/lab/paper (only the band file, the registry, metric_style.cpp and the pinned
#     copies) the output is the same.
#  3. A copy with one changed byte in C16.json exits 2 naming the file and its pin commit.
# cmake -DREPO_CHECK=<mg_repo_check> -DROOT=<repo> -DWORK=<folder> -P style_band_pinned.cmake
cmake_minimum_required(VERSION 3.25)
foreach(v REPO_CHECK ROOT WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "style_band_pinned: -D${v}=... is required")
    endif()
endforeach()
set(FAILS 0)
file(READ "${ROOT}/tests/repo_check/fixtures/style-band-sources/base-output.txt" base)
string(REPLACE "\r" "" base "${base}")

function(run_check root out_var)
    execute_process(COMMAND "${REPO_CHECK}" style-band-sources --root "${root}"
        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 120)
    string(REPLACE "\r" "" out "${out}${err}")
    set(${out_var} "${out}exit=${rc}\n" PARENT_SCOPE)
endfunction()

run_check("${ROOT}" real)
if(NOT real STREQUAL base)
    message("FAIL the repository output differs from the base output:\n${real}")
    math(EXPR FAILS "${FAILS} + 1")
endif()

set(copy "${WORK}/copy-root")
file(REMOVE_RECURSE "${WORK}")
foreach(rel docs/lab/engineering/rounds/round6/style-bands-sources.json docs/metrics/metric-registry.json
            src/analysis/metric_style.cpp)
    get_filename_component(dir "${copy}/${rel}" DIRECTORY)
    file(MAKE_DIRECTORY "${dir}")
    file(COPY "${ROOT}/${rel}" DESTINATION "${dir}")
endforeach()
file(MAKE_DIRECTORY "${copy}/tests/fixtures/style-bands")
file(COPY "${ROOT}/tests/fixtures/style-bands/literature" DESTINATION "${copy}/tests/fixtures/style-bands")
file(WRITE "${copy}/CMakePresets.json" "{}\n")
run_check("${copy}" copied)
if(NOT copied STREQUAL base)
    message("FAIL the copy root without docs/lab/paper gives another output:\n${copied}")
    math(EXPR FAILS "${FAILS} + 1")
endif()

file(APPEND "${copy}/tests/fixtures/style-bands/literature/C16.json" " ")
run_check("${copy}" planted)
if(NOT planted MATCHES "tests/fixtures/style-bands/literature/C16.json sha256 differs from its pin \\([0-9a-f]+:docs/lab/paper/evidence/literature/C16.json\\)"
   OR NOT planted MATCHES "exit=2\n$")
    message("FAIL a changed pinned copy was not refused with exit 2:\n${planted}")
    math(EXPR FAILS "${FAILS} + 1")
endif()
if(FAILS GREATER 0)
    message(FATAL_ERROR "style_band_pinned: ${FAILS} failure(s)")
endif()
message("style_band_pinned: OK (base output kept on the repository and on a copy root without docs/lab/paper; changed pin refused)")
