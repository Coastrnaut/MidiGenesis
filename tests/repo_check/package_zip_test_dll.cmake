# MG-2096 FR-002: a ZIP package with a test-only library is refused, named by its place in the package. The files are made up here; the
# same ZIP without that library gives no such line (it is refused for its missing files only).
#   cmake -DTOOL=<mg_repo_check> -DREPO=<repo> -DWORK=<dir> -P package_zip_test_dll.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
foreach(kind planted clean)
    set(pkg "${WORK}/${kind}/MidiGenesis")
    file(WRITE "${pkg}/bin/Qt6Core.dll" "made up")
    if(kind STREQUAL "planted")
        file(WRITE "${pkg}/bin/Qt6Test.dll" "made up")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${WORK}/${kind}.zip" --format=zip MidiGenesis
                    WORKING_DIRECTORY "${WORK}/${kind}" RESULT_VARIABLE rc)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "package_zip_test_dll: the ${kind} ZIP could not be made (exit ${rc})")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG_PKG_TOOL=${TOOL}" "-DMG_PKG_ZIP=${WORK}/${kind}.zip" "-DMG_PKG_WORK=${WORK}/${kind}-open"
                            -P "${REPO}/cmake/check_package.cmake"
                    WORKING_DIRECTORY "${WORK}" OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
    string(FIND "${out}${err}" "test-only library shipped: bin/Qt6Test.dll" named)
    string(FIND "${out}${err}" "test-only library" any)
    if(kind STREQUAL "planted" AND (rc EQUAL 0 OR named EQUAL -1))
        message(FATAL_ERROR "package_zip_test_dll: the ZIP with Qt6Test.dll was not refused by name (exit ${rc}):\n${out}${err}")
    elseif(kind STREQUAL "clean" AND (NOT any EQUAL -1 OR NOT "${out}${err}" MATCHES "FAIL: "))
        message(FATAL_ERROR "package_zip_test_dll: the ZIP without it: exit ${rc}:\n${out}${err}")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
message("package_zip_test_dll: OK")
