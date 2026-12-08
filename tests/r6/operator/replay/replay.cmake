# MG-740 (R6-185) agent-free operator replay checks (`cmake -P`, sessions recorded below the build tree with the real
# studio hosts): identity replay and its refusals, planted mismatches, and the end-to-end alias form with a mock
# provider step, a studio script step and the provider census. Included from tests/governance/CMakeLists.txt; needs
# Python 3 and the two studio hosts, like the MG-729 and MG-737 checks. Offline, 0 USD.
if(Python3_FOUND AND TARGET midigenesis_studio_core AND TARGET midigenesis_ws)
    set(_mg740 "${CMAKE_CURRENT_LIST_DIR}")
    foreach(_t "governance.r6_operator_replay_identity|replay_identity|r6_operator_replay_identity: OK|governance"
               "governance.r6_operator_replay_detects|replay_detects|r6_operator_replay_detects: OK|governance"
               "cli.r6_operator_replay|replay_cli|cli.r6_operator_replay: OK|cli")
        string(REPLACE "|" ";" _t "${_t}")
        list(GET _t 0 _name)
        list(GET _t 1 _script)
        list(GET _t 2 _pass)
        list(GET _t 3 _label)
        add_test(NAME ${_name}
                 COMMAND ${CMAKE_COMMAND} "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
                         "-DBIN=$<TARGET_FILE_DIR:midigenesis_studio_core>" "-DWS=$<TARGET_FILE:midigenesis_ws>"
                         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/${_script}" -P "${_mg740}/${_script}.cmake")
        set_tests_properties(${_name} PROPERTIES LABELS ${_label} TIMEOUT 600 PASS_REGULAR_EXPRESSION "${_pass}"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
        if(TARGET mg_evidence)  # MG-963: studio.py op forwards to mg_evidence; op-normalize and op-lint run there too
            set_property(TEST ${_name} APPEND PROPERTY ENVIRONMENT "MG_EVIDENCE=$<TARGET_FILE:mg_evidence>")
        endif()
    endforeach()
endif()
