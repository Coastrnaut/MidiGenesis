# MG-4203 (FR-005, SC-003): the table of governance checks says that nothing checks it since cf1b87619f; two planted
# copies are refused (plain string steps, reads only the table).
add_test(NAME governance.dispositions_note
    COMMAND ${CMAKE_COMMAND} "-DTABLE=${PROJECT_SOURCE_DIR}/tests/governance/dispositions.json"
            "-DWORK=${CMAKE_BINARY_DIR}/governance/dispositions_note"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/dispositions_note.cmake")
set_tests_properties(governance.dispositions_note PROPERTIES TIMEOUT 120 LABELS "governance"
    PASS_REGULAR_EXPRESSION "dispositions_note: OK")
