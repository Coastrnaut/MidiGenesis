# governance.r6_gate_redact_home: cmake/gate.cmake replaces the home folder in step logs with %USERPROFILE% before it
# hashes them (evidence logs are committed). Uses a fake home folder; inputs ROOT (source dir), WORK (scratch dir).
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(log "${WORK}/configure.log")
file(WRITE "${log}" "-- Found Python3: C:/Fake/Home/AppData/python.exe\n"
                    "native C:\\Fake\\Home\\x.txt\n"
                    "json \"C:\\\\Fake\\\\Home\\\\y\"\n"
                    "lower c:/fake/home/z\n")
execute_process(COMMAND "${CMAKE_COMMAND}" -E env USERPROFILE=C:\\Fake\\Home HOME=
                        "${CMAKE_COMMAND}" -DGATE_ACTION=redact "-DGATE_LOG=${log}" -P "${ROOT}/cmake/gate.cmake"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "FAIL redact exited ${rc}\n${out}\n${err}")
endif()
file(READ "${log}" text)
string(FIND "${text}" "Fake\\Home\\" b)
string(FIND "${text}" "Fake/Home/" f)
string(FIND "${text}" "fake/home/" l)
string(FIND "${text}" "Fake\\\\Home" j)
if(NOT b EQUAL -1 OR NOT f EQUAL -1 OR NOT l EQUAL -1 OR NOT j EQUAL -1)
    message(FATAL_ERROR "FAIL home folder left in the log:\n${text}")
endif()
string(REGEX MATCHALL "%USERPROFILE%" hits "${text}")
list(LENGTH hits n)
if(NOT n EQUAL 4)
    message(FATAL_ERROR "FAIL expected 4 redactions, got ${n}:\n${text}")
endif()
message(STATUS "r6_gate_redact_home: OK")
