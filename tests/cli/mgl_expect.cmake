# MG-161: runs one command and checks its exact exit code and (optionally) an output pattern and absent files.
# cmake -DEXE=<exe> -DARGS=<arg|arg|...> -DEXPECT=<code> [-DREGEX=<regex>] [-DNOTREGEX=<regex>] [-DABSENT=<file|file>] -P mgl_expect.cmake
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
string(REPLACE "|" ";" _args "${ARGS}")
execute_process(COMMAND "${EXE}" ${PROGRAM} ${_args} RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT "${_rc}" STREQUAL "${EXPECT}")
    message(FATAL_ERROR "exit code ${_rc}, expected ${EXPECT}\nargs: ${_args}\nstdout:\n${_out}\nstderr:\n${_err}")
endif()
if(DEFINED REGEX AND NOT "${_out}${_err}" MATCHES "${REGEX}")
    message(FATAL_ERROR "output does not match '${REGEX}'\nstdout:\n${_out}\nstderr:\n${_err}")
endif()
if(DEFINED NOTREGEX AND "${_out}${_err}" MATCHES "${NOTREGEX}")
    message(FATAL_ERROR "output must not match '${NOTREGEX}'
stdout:
${_out}
stderr:
${_err}")
endif()
if(DEFINED ABSENT)
    string(REPLACE "|" ";" _absent "${ABSENT}")
    foreach(_f IN LISTS _absent)
        if(EXISTS "${_f}")
            message(FATAL_ERROR "file must not exist: ${_f}")
        endif()
    endforeach()
endif()
message(STATUS "exit ${_rc} as expected")