# MG-662 (R6-061) cli.r6_ws_starts_without_qt_path: midigenesis_ws and midigenesis_ws_mcp start with the Qt bin folder
# absent from PATH (the build deploys the Qt runtime next to them). Script mode:
#   cmake -DWS=<exe> -DWS_MCP=<exe> -DDEPLOYED=ON|OFF -DQT_BIN=<dir> -DWORK=<scratch project dir> -P qt_path_test.cmake
# Every PATH entry that holds Qt6Core.dll is removed and QT_PLUGIN_PATH is unset before the programs run.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
if(NOT DEPLOYED)
    message(FATAL_ERROR "qt_path: the Qt runtime is not deployed next to the workspace tools (windeployqt was not found at "
                        "configure time); put the Qt bin folder ${QT_BIN} on PATH to run midigenesis_ws and midigenesis_ws_mcp")
endif()
set(_kept "")
set(_removed 0)
file(TO_CMAKE_PATH "$ENV{PATH}" _entries)
foreach(_e IN LISTS _entries)
    if(_e STREQUAL "")
        continue()
    endif()
    if(EXISTS "${_e}/Qt6Core.dll")
        math(EXPR _removed "${_removed} + 1")
        continue()
    endif()
    file(TO_NATIVE_PATH "${_e}" _n)
    list(APPEND _kept "${_n}")
endforeach()
list(JOIN _kept ";" _clean)
foreach(_exe IN ITEMS "${WS}" "${WS_MCP}")
    execute_process(COMMAND ${CMAKE_COMMAND} -E env --unset=QT_PLUGIN_PATH "PATH=${_clean}" "${_exe}" --version --json
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err TIMEOUT 120)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "qt_path: ${_exe} did not start without the Qt bin folder on PATH (exit ${_rc}): ${_err}")
    endif()
    if(NOT _out MATCHES "\"sourceCommit\"")
        message(FATAL_ERROR "qt_path: ${_exe} printed no build provenance: ${_out}")
    endif()
endforeach()
# The workspace store (Qt Sql driver plugin) also works without PATH: create a project and read it.
file(REMOVE_RECURSE "${WORK}")
execute_process(COMMAND ${CMAKE_COMMAND} -E env --unset=QT_PLUGIN_PATH "PATH=${_clean}" "${WS}" create "${WORK}" --title "qt path"
                RESULT_VARIABLE _rc ERROR_VARIABLE _err TIMEOUT 120)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "qt_path: midigenesis_ws create failed without the Qt bin folder on PATH (exit ${_rc}): ${_err}")
endif()
execute_process(COMMAND ${CMAKE_COMMAND} -E env --unset=QT_PLUGIN_PATH "PATH=${_clean}" "${WS}" studio info --project "${WORK}" --json
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err TIMEOUT 120)
if(NOT _rc EQUAL 0 OR NOT _out MATCHES "\"ok\": true")
    message(FATAL_ERROR "qt_path: midigenesis_ws studio info failed without the Qt bin folder on PATH (exit ${_rc}): ${_err}")
endif()
message(STATUS "qt_path: OK (removed ${_removed} Qt folder(s) from PATH; both programs started)")
