# MG-961: the skill texts themselves (heads, runbook table, no retired program), without Python.
add_test(NAME governance.operator_skills_table
         COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/operator_skills_table"
                 -P "${CMAKE_CURRENT_LIST_DIR}/skills_table.cmake")
set_tests_properties(governance.operator_skills_table PROPERTIES LABELS governance TIMEOUT 120
    PASS_REGULAR_EXPRESSION "operator_skills_table: OK" FAIL_REGULAR_EXPRESSION "(^|\n)FAIL ")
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
