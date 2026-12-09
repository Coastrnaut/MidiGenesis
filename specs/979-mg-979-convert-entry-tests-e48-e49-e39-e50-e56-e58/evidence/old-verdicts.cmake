# MG-979..982 evidence: old-side verdicts (equivalence-checklist 6.2 item 2). Runs each old tests/r6/eNN/test_eNN.py of
# ENTRIES on the current (merged) build exactly as its last Python registration ran it (main 7a6d2e0c6, the revision
# before the conversion merge 76f6a20f9: `python -I tests/r6/eNN/test_eNN.py [--midigenesis <bin>/midigenesis.exe
# --studio-core <bin>/midigenesis_studio_core.exe] [extra]`, cwd <build>/tests, MG_R7_ORACLE* on the oracle exports of
# the evidence.r7_oracle_* setup tests, MIDIGENESIS_TEST_SYSTEM_PREFS=neutral, MG_EVIDENCE). Writes one log per entry
# under WORK and one verdict line per entry to OUT:
#   <entry> verdict=<pass|fail> exit=<rc> seconds=<s> ok_line="<the r6_eNN OK line, or none>"
# A pass is the old registration's condition: the output matches `r6_eNN: OK` (PASS_REGULAR_EXPRESSION).
#   cmake -DROOT=<repo> -DBUILD=<build tree> -DPYTHON=<python> -DWORK=<scratch> -DOUT=<file>
#         -DENTRIES="e48:<oracle>[:<VAR>=<oracle>...][:nobins][:arg=<a>],e49:..." -P old-verdicts.cmake
# ENTRIES items are separated by ',' (no ';', which a wrapper would split): `<entry>:<oracle subfolder>` then optional fields:
# `<VAR>=<subfolder>` (an extra MG_R7_ORACLE_* variable), `nobins` (no binary arguments), `arg=<x>` (one extra argument).
cmake_minimum_required(VERSION 3.25)
foreach(_v ROOT BUILD PYTHON WORK OUT ENTRIES)
    if(NOT ${_v})
        message(FATAL_ERROR "old-verdicts: pass -D${_v}=")
    endif()
endforeach()
if(NOT TIMEOUT)
    set(TIMEOUT 1800)
endif()
set(_bin "${BUILD}/Release")
set(_oracle "${BUILD}/evidence/r7-oracle")
file(MAKE_DIRECTORY "${WORK}")
set(_out "")
string(REPLACE "," ";" ENTRIES "${ENTRIES}")
foreach(_item IN LISTS ENTRIES)
    string(REPLACE ":" ";" _f "${_item}")
    list(POP_FRONT _f _e _osub)
    set(_env "MIDIGENESIS_TEST_SYSTEM_PREFS=neutral" "MG_EVIDENCE=${_bin}/mg_evidence.exe" "MG_R7_ORACLE=${_oracle}/${_osub}")
    set(_args "--midigenesis" "${_bin}/midigenesis.exe" "--studio-core" "${_bin}/midigenesis_studio_core.exe")
    set(_extra "")
    foreach(_x IN LISTS _f)
        if(_x STREQUAL "nobins")
            set(_args "")
        elseif(_x MATCHES "^arg=(.*)$")
            list(APPEND _extra "${CMAKE_MATCH_1}")
        elseif(_x MATCHES "^([A-Z0-9_]+)=(.*)$")
            list(APPEND _env "${CMAKE_MATCH_1}=${_oracle}/${CMAKE_MATCH_2}")
        endif()
    endforeach()
    string(TIMESTAMP _t0 "%s")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env ${_env}
                            "${PYTHON}" -I "${ROOT}/tests/r6/${_e}/test_${_e}.py" ${_args} ${_extra}
                    WORKING_DIRECTORY "${BUILD}/tests" RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _er
                    TIMEOUT ${TIMEOUT})
    string(TIMESTAMP _t1 "%s")
    math(EXPR _secs "${_t1} - ${_t0}")
    file(WRITE "${WORK}/old-${_e}.log" "exit: ${_rc}\n--- stdout\n${_o}\n--- stderr\n${_er}\n")
    set(_verdict fail)
    set(_okl none)
    if("${_o}${_er}" MATCHES "(r6_${_e}: OK[^\r\n]*)")
        set(_verdict pass)
        set(_okl "${CMAKE_MATCH_1}")
    endif()
    string(APPEND _out "${_e} verdict=${_verdict} exit=${_rc} seconds=${_secs} ok_line=\"${_okl}\"\n")
    message(STATUS "${_e} verdict=${_verdict} exit=${_rc} seconds=${_secs}")
endforeach()
file(WRITE "${OUT}" "${_out}")
