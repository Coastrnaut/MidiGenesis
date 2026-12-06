# MG-766 (R6-201) cli.r6_engine_mode_transition: MG-760's `--engine-mode boundary-aware` also selects the transition
# step, on `midigenesis mgl compile` and `studio reproduce` (midigenesis_studio_core). Exit code decides.
#   US2-1 boundary-aware compile of a song whose only lead is a transition engine exits 0 and differs from default
#         (the BASS track is unchanged by both MG-760 and MG-766, so the difference is the transition step's);
#   US2-2 `--engine-mode default` equals no flag;
#   US2-3 reproduce reports engine_mode "boundary-aware" and its smf_sha256 equals the sha256 of the compile output;
#   US2-4 `--engine-mode transitions` (no new value) exits 2 naming both values, on both commands.
#   cmake -DMG=<midigenesis> -DCORE=<midigenesis_studio_core> -DSONG=<pickup_lead.mgl> -DWORK=<scratch dir> -P engine_mode_transition.cmake
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI

foreach(_v MG CORE SONG WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "engine_mode_transition: pass -D${_v}=...")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_failures 0)
macro(fail msg)
    message("FAIL ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

function(compile out_rc out_err mid)
    execute_process(COMMAND "${MG}" mgl compile "${SONG}" --out "${mid}" --seed 2 ${ARGN}
                    OUTPUT_QUIET ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    set(${out_rc} "${_rc}" PARENT_SCOPE)
    set(${out_err} "${_err}" PARENT_SCOPE)
endfunction()

compile(_rc_none _e "${WORK}/none.mid")
compile(_rc_def _e "${WORK}/default.mid" --engine-mode default)
compile(_rc_ba _e "${WORK}/boundary.mid" --engine-mode boundary-aware)
if(NOT _rc_none EQUAL 0 OR NOT _rc_def EQUAL 0 OR NOT _rc_ba EQUAL 0)
    fail("compile exits: none ${_rc_none}, default ${_rc_def}, boundary-aware ${_rc_ba} (want 0)")
else()
    file(SHA256 "${WORK}/none.mid" _sha_none)
    file(SHA256 "${WORK}/default.mid" _sha_def)
    file(SHA256 "${WORK}/boundary.mid" _sha_ba)
    if(NOT _sha_none STREQUAL _sha_def)
        fail("US2-2: --engine-mode default differs from no flag")
    endif()
    if(_sha_ba STREQUAL _sha_def)
        fail("US2-1: boundary-aware output of the transition lead equals default")
    endif()
endif()
compile(_rc_bad _err_bad "${WORK}/bad.mid" --engine-mode transitions)
if(NOT _rc_bad EQUAL 2 OR NOT _err_bad MATCHES "default" OR NOT _err_bad MATCHES "boundary-aware")
    fail("US2-4 compile: --engine-mode transitions exit ${_rc_bad} (want 2, naming both values): ${_err_bad}")
endif()
if(EXISTS "${WORK}/bad.mid")
    fail("US2-4 compile: a refused mode wrote an output file")
endif()

# Sets <out_mode> and <out_sha> from `studio reproduce --json`.
function(reproduce out_rc out_text)
    execute_process(COMMAND "${CORE}" studio reproduce --mgl "${SONG}" --seed 2 ${ARGN} --json
                    OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    set(${out_rc} "${_rc}" PARENT_SCOPE)
    set(${out_text} "${_out}${_err}" PARENT_SCOPE)
endfunction()
function(field out text key)
    string(JSON _v ERROR_VARIABLE _e GET "${text}" result ${key})
    if(_e)
        string(JSON _v ERROR_VARIABLE _e2 GET "${text}" ${key})
    endif()
    set(${out} "${_v}" PARENT_SCOPE)
endfunction()

reproduce(_rc _txt --engine-mode boundary-aware)
field(_mode "${_txt}" engine_mode)
field(_sha "${_txt}" smf_sha256)
if(NOT _rc EQUAL 0 OR NOT _mode STREQUAL "boundary-aware")
    fail("US2-3: reproduce --engine-mode boundary-aware exit ${_rc}, engine_mode '${_mode}'")
elseif(DEFINED _sha_ba AND NOT _sha STREQUAL _sha_ba)
    fail("US2-3: reproduce smf_sha256 ${_sha} differs from the compile output ${_sha_ba}")
endif()
reproduce(_rc _txt)
field(_mode "${_txt}" engine_mode)
field(_sha "${_txt}" smf_sha256)
if(NOT _rc EQUAL 0 OR NOT _mode STREQUAL "default")
    fail("US2-3: reproduce without the flag exit ${_rc}, engine_mode '${_mode}' (want default)")
elseif(DEFINED _sha_def AND NOT _sha STREQUAL _sha_def)
    fail("US2-3: default reproduce smf_sha256 ${_sha} differs from the default compile ${_sha_def}")
endif()
reproduce(_rc _txt --engine-mode transitions)
if(NOT _rc EQUAL 2 OR NOT _txt MATCHES "studio\\.usage\\.engine_mode" OR NOT _txt MATCHES "boundary-aware")
    fail("US2-4 reproduce: --engine-mode transitions exit ${_rc} (want 2, studio.usage.engine_mode naming both values)")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "r6_engine_mode_transition: ${_failures} failure(s)")
endif()
message("r6_engine_mode_transition: OK")
