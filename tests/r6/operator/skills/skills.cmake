# MG-810 (R6-187) operator skill checks (`cmake -P` drivers running one embedded check script with `python -I`):
# skill frontmatter and runbook hashes, command lines and entry ids, and offline-entry coverage of the family runbooks.
# Included from tests/governance/CMakeLists.txt. Without midigenesis_ws the studio lines and the transcript header are
# not checked (a skip line is printed). Offline, 0 USD.
if(Python3_FOUND)
    set(_mg810_ws "")
    if(TARGET midigenesis_ws)
        set(_mg810_ws "$<TARGET_FILE:midigenesis_ws>")
    endif()
    foreach(_c lint commands cover)
        add_test(NAME governance.r6_operator_skills_${_c}
                 COMMAND ${CMAKE_COMMAND} "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
                         "-DWS=${_mg810_ws}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg810_skills_${_c}"
                         -P "${CMAKE_CURRENT_LIST_DIR}/skills_${_c}.cmake")
        set_tests_properties(governance.r6_operator_skills_${_c} PROPERTIES LABELS governance TIMEOUT 300
            PASS_REGULAR_EXPRESSION "r6_operator_skills_${_c}: OK"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
endif()
# MG-961 governance.r7_skills_executables: the skills' dry paths and the row O9 exit-code cases, old (studio.py op,
# run_experiment.py, the pre-MG-961 lines in old_commands.txt) against new (mg_evidence op/run, the current skill text).
if(Python3_FOUND AND TARGET midigenesis_ws AND TARGET mg_evidence)
    add_test(NAME governance.r7_skills_executables
             COMMAND ${CMAKE_COMMAND} "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
                     "-DEVIDENCE=$<TARGET_FILE:mg_evidence>" "-DBIN=$<TARGET_FILE_DIR:midigenesis_ws>"
                     "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_skills_executables"
                     -P "${CMAKE_CURRENT_LIST_DIR}/skills_executables.cmake")
    set_tests_properties(governance.r7_skills_executables PROPERTIES LABELS governance TIMEOUT 900
        PASS_REGULAR_EXPRESSION "r7_skills_executables: OK" FAIL_REGULAR_EXPRESSION "(^|\n)FAIL "
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen;MG_EVIDENCE_PYTHON=${Python3_EXECUTABLE}")
endif()
