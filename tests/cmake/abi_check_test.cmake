# cmake -P test for the Qt ABI policy (MG-002/MG-003). Fails (FATAL_ERROR) on any mismatch.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/MidiGenesisAbiCheck.cmake")
set(cases
    "C:/Qt/6.11.1/msvc2022_64|6.11.1|OK"
    "D:/tools/Qt/6.8.0/msvc2019_64|6.8.0|OK"
    "C:/Qt/6.8.0/mingw_64|6.8.0|FAIL"
    "C:/Qt/6.8.0/llvm-mingw_64|6.8.0|FAIL"
    "C:/Qt/6.4.3/msvc2019_64|6.4.3|FAIL"
    "C:/Qt/6.8.0/msvc2019|6.8.0|FAIL"
    "C:/vcpkg/installed/x64-windows|6.8.0|WARN")
foreach(c IN LISTS cases)
    string(REPLACE "|" ";" parts "${c}")
    list(GET parts 0 prefix)
    list(GET parts 1 ver)
    list(GET parts 2 expect)
    mg_check_qt_abi("${prefix}" "${ver}" r)
    if(NOT r MATCHES "^${expect}")
        message(FATAL_ERROR "ABI check for ${prefix} ${ver}: expected ${expect}, got ${r}")
    endif()
endforeach()
message(STATUS "abi_check_test: all cases passed")
