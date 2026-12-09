# MG-979..982 evidence: the old/new mutation run of one feature's converted entry tests (equivalence-checklist 6.2 item
# 5, MG-966 driver). For each entry of ENTRIES it runs tests/r6/r7/entry_mutation_run.cmake with the entry's case spec
# <FEATURE>/evidence/test_eNN.mutations.txt (old side: the old test_eNN.py on a scratch copy with one literal changed, on
# the entry's oracle export; new side: mg_core_tests r6_eNN with --case-alias, --plant-override or --mutate), writing
# <FEATURE>/evidence/test_eNN.mutation-cases.txt (driver cases) and test_eNN.mutation-log.txt (driver log), then the
# feature summary <FEATURE>/evidence/mutation.log: one `<entry>: <driver last line>` per entry and a last line
# `mutation run: OK entries=<n> cases=<m>` only when every entry's run is OK. Run before the removal of the old files.
#   cmake -DROOT=<repo> -DBUILD=<build tree> -DPYTHON=<python> -DWORK=<scratch> -DFEATURE=<specs/... folder>
#         -DENTRIES="e48:e48,e39:e39:MG_R7_ORACLE_E32=e32:MG_R7_ORACLE_RUNNER=runner,..." -P mutation-run.cmake
# ENTRIES: `<entry>:<oracle subfolder of BUILD/evidence/r7-oracle>` then optional `<VAR>=<subfolder>` environment
# variables the old test reads (set for the whole entry run), items separated by ','.
cmake_minimum_required(VERSION 3.25)
foreach(_v ROOT BUILD PYTHON WORK FEATURE ENTRIES)
    if(NOT ${_v})
        message(FATAL_ERROR "mutation-run: pass -D${_v}=")
    endif()
endforeach()
set(_bin "${BUILD}/Release")
set(_oracle "${BUILD}/evidence/r7-oracle")
set(_exe "")
if(CMAKE_HOST_WIN32)
    set(_exe ".exe")
endif()
string(REPLACE "," ";" ENTRIES "${ENTRIES}")
set(_summary "")
set(_bad 0)
set(_n 0)
set(_cases 0)
foreach(_item IN LISTS ENTRIES)
    string(REPLACE ":" ";" _f "${_item}")
    list(POP_FRONT _f _e _osub)
    foreach(_x IN LISTS _f)
        if(_x MATCHES "^([A-Z0-9_]+)=(.*)$")
            set(ENV{${CMAKE_MATCH_1}} "${_oracle}/${CMAKE_MATCH_2}")
        endif()
    endforeach()
    set(ENV{MIDIGENESIS_TEST_SYSTEM_PREFS} neutral)
    set(ENV{MG_EVIDENCE} "${_bin}/mg_evidence${_exe}")
    math(EXPR _n "${_n} + 1")
    set(_spec "${FEATURE}/evidence/test_${_e}.mutations.txt")
    set(_log "${FEATURE}/evidence/test_${_e}.mutation-log.txt")
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DSRC=${ROOT}" "-DWORK=${WORK}/${_e}" "-DSPEC=${_spec}" "-DENTRY=${_e}"
                            "-DORACLE=${_oracle}/${_osub}" "-DPYTHON=${PYTHON}" "-DBIN=${_bin}"
                            "-DCORE_TESTS=${_bin}/mg_core_tests${_exe}"
                            "-DCASES_OUT=${FEATURE}/evidence/test_${_e}.mutation-cases.txt" "-DLOG=${_log}"
                            -P "${ROOT}/tests/r6/r7/entry_mutation_run.cmake"
                    RESULT_VARIABLE _rc OUTPUT_QUIET ERROR_QUIET)
    set(_last "no log")
    if(EXISTS "${_log}")
        file(STRINGS "${_log}" _ll REGEX "^mutation run: ")
        if(_ll)
            list(GET _ll -1 _last)
        endif()
        if(_last MATCHES "cases=([0-9]+)")
            math(EXPR _cases "${_cases} + ${CMAKE_MATCH_1}")
        endif()
    endif()
    if(NOT _rc EQUAL 0 OR NOT _last MATCHES "^mutation run: OK")
        math(EXPR _bad "${_bad} + 1")
    endif()
    string(APPEND _summary "${_e}: ${_last}\n")
    foreach(_x IN LISTS _f)
        if(_x MATCHES "^([A-Z0-9_]+)=")
            unset(ENV{${CMAKE_MATCH_1}})
        endif()
    endforeach()
endforeach()
if(_bad EQUAL 0)
    string(APPEND _summary "mutation run: OK entries=${_n} cases=${_cases}\n")
else()
    string(APPEND _summary "mutation run: FAILED ${_bad} of ${_n} entries\n")
endif()
file(WRITE "${FEATURE}/evidence/mutation.log" "${_summary}")
message("${_summary}")
if(NOT _bad EQUAL 0)
    message(FATAL_ERROR "mutation-run: ${_bad} entries failed")
endif()
