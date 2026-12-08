# MG-966 (Round 7 HA): test-only stand-in builder for mutation cases. Copies one script to OUT with one literal text
# replaced (FROM -> TO; the replacement must change the copy), then runs the copy and passes its output and exit status
# through. Used for inverted-condition cases of assertions that no planted input can reach (for example a check's own
# self-test patterns). Tracked files are never edited: only the copy under the mutation work folder changes.
#   cmake -DFILE=<script> -DFROM=<text> -DTO=<text> -DOUT=<copy> -DKIND=python|cmake [-DPYTHON=<exe>]
#         [-DARGS=<arg>[;<arg>...]] -P tests/harness/mutate_copy.cmake
# KIND=python runs `<PYTHON> -I <copy> <ARGS>`; KIND=cmake runs `cmake <ARGS> -P <copy>` (ARGS are -D definitions).
# The copy is written beside OUT's folder name so a script that locates the repository from its own path should be
# given its root explicitly in ARGS.
cmake_minimum_required(VERSION 3.25)
foreach(_v FILE OUT KIND)
    if(NOT ${_v})
        message(FATAL_ERROR "mutate_copy: pass -D${_v}=")
    endif()
endforeach()
file(READ "${FILE}" _text)
string(REPLACE "<BAR>" "|" FROM "${FROM}")
string(REPLACE "<BAR>" "|" TO "${TO}")
string(FIND "${_text}" "${FROM}" _at)
if(_at LESS 0 OR FROM STREQUAL "")
    message(FATAL_ERROR "mutate_copy: '${FROM}' not found in ${FILE}; the stand-in would equal the original")
endif()
string(REPLACE "${FROM}" "${TO}" _copy "${_text}")
file(WRITE "${OUT}" "${_copy}")
if(KIND STREQUAL "python")
    if(NOT PYTHON)
        message(FATAL_ERROR "mutate_copy: pass -DPYTHON= for KIND=python")
    endif()
    execute_process(COMMAND "${PYTHON}" -I "${OUT}" ${ARGS} RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
elseif(KIND STREQUAL "cmake")
    execute_process(COMMAND "${CMAKE_COMMAND}" ${ARGS} -P "${OUT}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
else()
    message(FATAL_ERROR "mutate_copy: KIND must be python or cmake")
endif()
message("${_o}${_e}")
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "mutate_copy: stand-in exited ${_rc}")
endif()
