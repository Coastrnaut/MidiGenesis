# MG-978/MG-979 (the platform plan HD): the old-versus-new mutation run of one converted entry test (equivalence-checklist T2,
# MG-966 driver tests/harness/mutation_driver.cmake). SPEC lists the cases, one per line (`#` comments):
#   copy: <repo dir>,<repo dir>...                  folders the old Python test needs in each old-side tree
#   old-args: <arguments>                           optional: arguments appended to every old-side command (MG-981:
#                                                   `--studio-core @BIN@/midigenesis_studio_core.exe` for an old test
#                                                   whose runner dry run needs the release folder); default none
#   <id>|<baseline|mutation>|<old file>|<old literal>|<new literal>|<new arguments>
# Old side: `MG_R7_ORACLE=<tree>-oracle python -I <tree>/tests/r6/eNN/test_eNN.py` on a tree written by
# entry_mutation_prep.cmake, with the one literal of <old file> replaced (a test file path, or oracle/<path> for the
# oracle analysis copy). New side: `mg_core_tests r6_eNN --evidence --src --work` plus <new arguments>
# (--plant-override NAME=JSON, --case-alias CASE=OTHER). Writes the driver case file CASES_OUT and the log LOG.
#   cmake -DSRC= -DWORK= -DSPEC= -DENTRY=eNN -DORACLE= -DPYTHON= -DBIN= -DCORE_TESTS= -DCASES_OUT= -DLOG=
#         -P tests/r6/r7/entry_mutation_run.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v SRC WORK SPEC ENTRY ORACLE PYTHON BIN CORE_TESTS CASES_OUT LOG)
    if(NOT ${_v})
        message(FATAL_ERROR "entry_mutation_run: pass -D${_v}=")
    endif()
endforeach()
file(STRINGS "${SPEC}" _lines ENCODING UTF-8)
set(_copy "")
set(_oldargs "")
set(_cases "# ${ENTRY} mutation cases generated from ${SPEC} (id|kind|old command|old condition|new command|new condition)\n")
set(_exe "")
if(CMAKE_HOST_WIN32)
    set(_exe ".exe")
endif()
foreach(_l IN LISTS _lines)
    if(_l MATCHES "^#" OR _l STREQUAL "")
        continue()
    endif()
    if(_l MATCHES "^copy: (.*)$")
        set(_copy "${CMAKE_MATCH_1}")
        continue()
    endif()
    if(_l MATCHES "^old-args: (.*)$")
        set(_oldargs " ${CMAKE_MATCH_1}")
        continue()
    endif()
    string(REPLACE "|" ";" _f "${_l}")
    list(LENGTH _f _n)
    if(NOT _n EQUAL 6)
        message(FATAL_ERROR "entry_mutation_run: a case needs 6 fields: ${_l}")
    endif()
    list(GET _f 0 _id)
    list(GET _f 1 _kind)
    list(GET _f 2 _file)
    list(GET _f 3 _old)
    list(GET _f 4 _new)
    list(GET _f 5 _nargs)
    set(_prep "-DSRC=${SRC}" "-DWORK=${WORK}" "-DNAME=${_id}" "-DCOPY=${_copy}" "-DORACLE=${ORACLE}")
    if(_file)
        list(APPEND _prep "-DFILE=${_file}" "-DOLD=${_old}" "-DNEW=${_new}")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" ${_prep} -P "${CMAKE_CURRENT_LIST_DIR}/entry_mutation_prep.cmake"
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "entry_mutation_run: prep ${_id} failed: ${_o}${_e}")
    endif()
    set(_oldcmd "@CMAKE@ -E env MG_R7_ORACLE=@WORK@/${_id}-oracle @PYTHON@ -I @WORK@/${_id}/tests/r6/${ENTRY}/test_${ENTRY}.py${_oldargs}")
    set(_newcmd "@CORE_TESTS@ r6_${ENTRY} --evidence @BIN@/mg_evidence${_exe} --src @SRC@ --python @PYTHON@ --work @WORK@/${_id}-new ${_nargs}")
    string(APPEND _cases "${_id}|${_kind}|${_oldcmd}|pass=r6_${ENTRY}: OK|${_newcmd}|pass=r6_${ENTRY}: OK\n")
endforeach()
file(WRITE "${CASES_OUT}" "${_cases}")
execute_process(COMMAND "${CMAKE_COMMAND}" -DMODE=run "-DCASES=${CASES_OUT}" "-DLOG=${LOG}" "-DWORK=${WORK}"
                        "-DPYTHON=${PYTHON}" "-DCORE_TESTS=${CORE_TESTS}" "-DSRC=${SRC}" "-DBIN=${BIN}" -DTIMEOUT=900
                        -P "${SRC}/tests/harness/mutation_driver.cmake"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
message("${_o}${_e}")
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "entry_mutation_run ${ENTRY}: driver exit ${_rc}")
endif()
