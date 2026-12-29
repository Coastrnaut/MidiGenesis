# MG-737 operator transcript checks (`cmake -P`, planted cases on scratch sessions below the build tree):
# the hash chain and its tamper cases and redaction of secret-like arguments. The schema check and the check of the dirty
# source tree state (MG-888, transcript_dirty.cmake) are not registered since cf1b87619f. Included from tests/governance/CMakeLists.txt; needs Python 3 and the two studio
# hosts, like the MG-729 checks.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
if(Python3_FOUND AND TARGET midigenesis_studio_core AND TARGET midigenesis_ws)
    set(_mg737 "${CMAKE_CURRENT_LIST_DIR}")
    foreach(_name chain redaction)
        add_test(NAME governance.r6_operator_transcript_${_name}
                 COMMAND ${CMAKE_COMMAND} "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
                         "-DBIN=$<TARGET_FILE_DIR:midigenesis_studio_core>"
                         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_operator_transcript_${_name}"
                         -P "${_mg737}/transcript_${_name}.cmake")
        set_tests_properties(governance.r6_operator_transcript_${_name} PROPERTIES LABELS governance TIMEOUT 600
            PASS_REGULAR_EXPRESSION "r6_operator_transcript_${_name}: OK"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
endif()
