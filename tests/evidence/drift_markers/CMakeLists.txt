# MG-1933 AC-1: evidence.r8_drift_markers, `mg_evidence tables drift` on planted copies of the real manuscript with the
# committed fixture tables' markers (DRF-017, DRF-018, DRF-030, DRF-031, DRF-032). The manuscript is read only.
if(TARGET mg_evidence)
    add_test(NAME evidence.r8_drift_markers
             COMMAND ${CMAKE_COMMAND} "-DEVIDENCE=$<TARGET_FILE:mg_evidence>" "-DREPO=${PROJECT_SOURCE_DIR}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_drift_markers"
                     -P "${CMAKE_CURRENT_LIST_DIR}/drift_markers_test.cmake")
    set_tests_properties(evidence.r8_drift_markers PROPERTIES LABELS evidence TIMEOUT 300
                         FAIL_REGULAR_EXPRESSION "FAIL drift_markers:")
endif()
