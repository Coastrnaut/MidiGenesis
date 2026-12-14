# Tool-then-check driver of batch plan item 269 (MG-845); run as `cmake -P`. Starts a program whose output a repository check
# reads (the studio replay tool for ux-baseline, the palette dump for the design-tokens oracle), then runs
# `mg_repo_check <check> --root <root> <check args> --raw <stdout file> --tool-exit <code> --tool-stderr <stderr file>
# --elapsed-s <seconds>` [--revision <git short revision>] [--date <YYYY-MM-DD>]. The checker starts no process.
# Inputs: MG_RC_EXE, MG_RC_CHECK, MG_RC_ROOT, MG_RC_TOOL, MG_RC_TOOL_ARGC/MG_RC_TOOL_ARG<i>, MG_RC_ARGC/MG_RC_ARG<i>,
# MG_RC_WORK (folder for the captured output; default: <current folder>/repo_check_work), optional MG_RC_TIMEOUT
# (default 600 s), MG_RC_ADD_REVISION and MG_RC_GIT (append --revision), MG_RC_ADD_DATE (append --date).
# Portable: execute_process, file() and string() only; no cmd or powershell.
cmake_minimum_required(VERSION 3.25)
foreach(var MG_RC_EXE MG_RC_CHECK MG_RC_ROOT MG_RC_TOOL)
    if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
        message(FATAL_ERROR "r6-269 tool driver: ${var} is required")
    endif()
endforeach()
if(NOT MG_RC_WORK)
    set(MG_RC_WORK "${CMAKE_CURRENT_BINARY_DIR}/repo_check_work")
endif()
if(NOT MG_RC_TIMEOUT)
    set(MG_RC_TIMEOUT 600)
endif()
file(MAKE_DIRECTORY "${MG_RC_WORK}")
set(tool_args "")
if(MG_RC_TOOL_ARGC GREATER 0)
    math(EXPR last "${MG_RC_TOOL_ARGC} - 1")
    foreach(i RANGE 0 ${last})
        list(APPEND tool_args "${MG_RC_TOOL_ARG${i}}")
    endforeach()
endif()
set(check_args "")
if(MG_RC_ARGC GREATER 0)
    math(EXPR last "${MG_RC_ARGC} - 1")
    foreach(i RANGE 0 ${last})
        list(APPEND check_args "${MG_RC_ARG${i}}")
    endforeach()
endif()
set(out_file "${MG_RC_WORK}/${MG_RC_CHECK}.stdout")
set(err_file "${MG_RC_WORK}/${MG_RC_CHECK}.stderr")
string(TIMESTAMP t0 "%s%f" UTC)
execute_process(
    COMMAND "${MG_RC_TOOL}" ${tool_args}
    WORKING_DIRECTORY "${MG_RC_ROOT}"
    OUTPUT_FILE "${out_file}"
    ERROR_FILE "${err_file}"
    RESULT_VARIABLE tool_rc
    TIMEOUT ${MG_RC_TIMEOUT})
string(TIMESTAMP t1 "%s%f" UTC)
# %s%f is seconds followed by six microsecond digits: the difference is in microseconds.
math(EXPR elapsed_us "${t1} - ${t0}")
math(EXPR elapsed_s "${elapsed_us} / 1000000")
math(EXPR elapsed_frac "(${elapsed_us} % 1000000) / 1000")
string(LENGTH "${elapsed_frac}" frac_len)
if(frac_len EQUAL 1)
    set(elapsed_frac "00${elapsed_frac}")
elseif(frac_len EQUAL 2)
    set(elapsed_frac "0${elapsed_frac}")
endif()
if(NOT tool_rc MATCHES "^-?[0-9]+$")
    string(REPLACE " " "_" tool_rc "${tool_rc}")
endif()
set(extra "")
if(MG_RC_ADD_REVISION)
    set(rev "unknown")
    if(MG_RC_GIT)
        execute_process(COMMAND "${MG_RC_GIT}" -C "${MG_RC_ROOT}" rev-parse --short HEAD
            OUTPUT_VARIABLE rev_out OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE rev_rc ERROR_QUIET)
        if(rev_rc EQUAL 0 AND NOT rev_out STREQUAL "")
            set(rev "${rev_out}")
        endif()
    endif()
    list(APPEND extra --revision "${rev}")
endif()
if(MG_RC_ADD_DATE)
    string(TIMESTAMP today "%Y-%m-%d")
    list(APPEND extra --date "${today}")
endif()
execute_process(
    COMMAND "${MG_RC_EXE}" ${MG_RC_CHECK} --root "${MG_RC_ROOT}" ${check_args}
        --raw "${out_file}" --tool-exit "${tool_rc}" --tool-stderr "${err_file}" --elapsed-s "${elapsed_s}.${elapsed_frac}" ${extra}
    RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "mg_repo_check ${MG_RC_CHECK} exited with ${rc}")
endif()
