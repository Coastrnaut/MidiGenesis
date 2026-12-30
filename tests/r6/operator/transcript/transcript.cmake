# MG-737 operator transcript checks (`cmake -P`, planted cases on scratch sessions below the build tree):
# the hash chain and its tamper cases, redaction of secret-like arguments, and the dirty source tree state in the header
# (MG-888, transcript_dirty.cmake; away from cf1b87619f, back since 2026-12-29).
# The dirty case runs in the gate (MG_GATE_GOVERNANCE in tests/gate_scope.cmake), the other two only with the
# registered-run suite. Included from tests/governance/CMakeLists.txt; needs Python 3 and the two studio hosts, like the
# MG-729 checks.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
if(Python3_FOUND AND TARGET midigenesis_studio_core AND TARGET midigenesis_ws)
    set(_mg737 "${CMAKE_CURRENT_LIST_DIR}")
    foreach(_name chain redaction dirty)
        add_test(NAME governance.r6_operator_transcript_${_name}
                 COMMAND ${CMAKE_COMMAND} "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
                         "-DBIN=$<TARGET_FILE_DIR:midigenesis_studio_core>"
                         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_operator_transcript_${_name}"
                         -P "${_mg737}/transcript_${_name}.cmake")
        set_tests_properties(governance.r6_operator_transcript_${_name} PROPERTIES LABELS governance TIMEOUT 600
            PASS_REGULAR_EXPRESSION "r6_operator_transcript_${_name}: OK"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
        if(TARGET mg_evidence)  # MG-963: studio.py op forwards to mg_evidence; the one of this build, not another tree's
            set_property(TEST governance.r6_operator_transcript_${_name} APPEND PROPERTY ENVIRONMENT "MG_EVIDENCE=$<TARGET_FILE:mg_evidence>")
        endif()
    endforeach()
endif()
# The schema check and the redaction check without Python, in every gate (MG_GATE_JOINED_TESTS in tests/gate_scope.cmake): the
# same scripts ask mg_evidence itself, the program that studio.py op forwards to. Red when a transcript holds a field or a value
# that its schema doesn't allow, and when a key given as an argument is echoed, stored or let through.
if(TARGET mg_evidence AND TARGET midigenesis_studio_core AND TARGET midigenesis_ws)
    foreach(_name schema redaction)
        add_test(NAME evidence.op_transcript_${_name}
                 COMMAND ${CMAKE_COMMAND} "-DOP_EXE=$<TARGET_FILE:mg_evidence>" "-DREPO=${PROJECT_SOURCE_DIR}"
                         "-DBIN=$<TARGET_FILE_DIR:midigenesis_studio_core>"
                         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/op_transcript_${_name}"
                         -P "${CMAKE_CURRENT_LIST_DIR}/transcript_${_name}.cmake")
        set_tests_properties(evidence.op_transcript_${_name} PROPERTIES LABELS evidence TIMEOUT 300
            PASS_REGULAR_EXPRESSION "r6_operator_transcript_${_name}: OK"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
endif()
