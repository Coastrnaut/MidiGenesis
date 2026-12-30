# MG-729: helpers shared by the operator wrapper checks (`cmake -P`). Inputs: PYTHON (or OP_EXE, the mg_evidence that the
# wrapper forwards to: then no Python is started), REPO; WORK for scripts that start the wrapper. A failure is collected with mg_op_fail and reported by mg_op_report as "<name>: OK" or
# "<name>: FAILED (n)".
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
set(MG_OP_FAILURES "")
set(MG_OP_STUDIO "${REPO}/scripts/experiments/studio.py")

function(mg_op_fail message)
    message(STATUS "error: ${message}")
    set(MG_OP_FAILURES "${MG_OP_FAILURES};${message}" PARENT_SCOPE)
endfunction()

# mg_op(<prefix> <args...>): runs `python -I studio.py op <args...>`, or `OP_EXE op <args...>`; sets <prefix>_CODE, <prefix>_OUT, <prefix>_ERR.
function(mg_op prefix)
    set(tool "${PYTHON}" -I "${MG_OP_STUDIO}")
    if(DEFINED OP_EXE)
        set(tool "${OP_EXE}")
    endif()
    execute_process(COMMAND ${tool} op ${ARGN}
                    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 900)
    set(${prefix}_CODE "${code}" PARENT_SCOPE)
    set(${prefix}_OUT "${out}" PARENT_SCOPE)
    set(${prefix}_ERR "${err}" PARENT_SCOPE)
endfunction()

# mg_op_expect(<prefix> <code> <outcome or -> <label>): checks the exit code, ok/outcome of the JSON on stdout.
function(mg_op_expect prefix code outcome label)
    set(failures "${MG_OP_FAILURES}")
    if(NOT "${${prefix}_CODE}" STREQUAL "${code}")
        list(APPEND failures "${label}: exit ${${prefix}_CODE}, expected ${code} (stderr: ${${prefix}_ERR})")
    endif()
    string(JSON schema ERROR_VARIABLE jerr GET "${${prefix}_OUT}" schema)
    if(jerr OR NOT schema STREQUAL "mg.r6.operator/0")
        list(APPEND failures "${label}: stdout is not one mg.r6.operator/0 document")
    elseif(NOT outcome STREQUAL "-")
        string(JSON got ERROR_VARIABLE jerr GET "${${prefix}_OUT}" result outcome)
        if(jerr OR NOT got STREQUAL outcome)
            list(APPEND failures "${label}: outcome '${got}', expected '${outcome}'")
        endif()
    endif()
    foreach(f IN LISTS failures)
        if(NOT f IN_LIST MG_OP_FAILURES)
            message(STATUS "error: ${f}")
        endif()
    endforeach()
    set(MG_OP_FAILURES "${failures}" PARENT_SCOPE)
endfunction()

# mg_op_children(<var> <transcript>): number of child records in a transcript.
function(mg_op_children var transcript)
    file(STRINGS "${transcript}" lines REGEX "\"kind\":\"child\"")
    list(LENGTH lines n)
    set(${var} ${n} PARENT_SCOPE)
endfunction()

function(mg_op_report name detail)
    set(failures "${MG_OP_FAILURES}")
    list(REMOVE_ITEM failures "")
    list(LENGTH failures n)
    if(n GREATER 0)
        message(FATAL_ERROR "${name}: FAILED (${n})")
    endif()
    message(STATUS "${name}: OK (${detail})")
endfunction()
