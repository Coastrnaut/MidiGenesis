# MG-1017 (the refactor plan F36): tests of `mg_evidence sources check` (tools/evidence/sources.cpp). Included from
# tests/evidence/CMakeLists.txt; mg_evidence exists only with MIDIGENESIS_BUILD_RESEARCH_TOOLS (MG-1013), so the tests
# are registered only with it. Hand fixtures under fixtures/ and the MG-663 fixture root only; nothing under
# docs/lab/paper but integrate.py (read-only, the oracle's rule) and nothing under out/ is read. Every test ends with
# a non-zero exit on failure (no pass pattern alone).
if(TARGET mg_evidence)
    foreach(_mg_case keys recount claims privacy report)
        add_test(NAME evidence.r8_sources_${_mg_case}
                 COMMAND ${CMAKE_COMMAND} "-DEVIDENCE=$<TARGET_FILE:mg_evidence>"
                         "-DFIXTURES=${CMAKE_CURRENT_LIST_DIR}/fixtures"
                         "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_sources_${_mg_case}" -DCASE=${_mg_case}
                         -P "${CMAKE_CURRENT_LIST_DIR}/sources_check_test.cmake")
        set_tests_properties(evidence.r8_sources_${_mg_case} PROPERTIES LABELS evidence TIMEOUT 300
                             FAIL_REGULAR_EXPRESSION "FAIL ${_mg_case}:")
    endforeach()
    if(Python3_EXECUTABLE)
        add_test(NAME evidence.r8_sources_equivalence
                 COMMAND ${CMAKE_COMMAND} "-DEVIDENCE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                         "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_sources_equivalence"
                         -P "${CMAKE_CURRENT_LIST_DIR}/equivalence_test.cmake")
        set_tests_properties(evidence.r8_sources_equivalence PROPERTIES LABELS evidence TIMEOUT 600
                             FAIL_REGULAR_EXPRESSION "FAIL equivalence:")
    endif()
    add_test(NAME evidence.r8_sources_dispositions
             COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_sources_dispositions"
                     -P "${CMAKE_CURRENT_LIST_DIR}/dispositions_check.cmake")
    set_tests_properties(evidence.r8_sources_dispositions PROPERTIES LABELS evidence TIMEOUT 300
                         FAIL_REGULAR_EXPRESSION "FAIL dispositions:")

    # FR-009: the link closure of mg_evidence, written once every target exists (deferred to the end of the configure).
    set(MG_R8_SOURCES_CLOSURE "${CMAKE_BINARY_DIR}/evidence/r8_sources_no_network/closure.txt")
    function(mg_r8_sources_write_closure path)
        mg_link_closure(mg_evidence _mg_items FOLLOW_IMPORTED FOLLOW_GENEX)
        list(JOIN _mg_items "\n" _mg_text)
        file(WRITE "${path}" "${_mg_text}\n")
    endfunction()
    # The path goes into the deferred call as a literal (the call runs in the top directory's scope).
    cmake_language(EVAL CODE
        "cmake_language(DEFER DIRECTORY \"${PROJECT_SOURCE_DIR}\" CALL mg_r8_sources_write_closure [==[${MG_R8_SOURCES_CLOSURE}]==])")
    add_test(NAME evidence.r8_sources_no_network
             COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}" "-DCLOSURE=${MG_R8_SOURCES_CLOSURE}"
                     -P "${CMAKE_CURRENT_LIST_DIR}/no_network.cmake")
    set_tests_properties(evidence.r8_sources_no_network PROPERTIES LABELS evidence TIMEOUT 120
                         FAIL_REGULAR_EXPRESSION "FAIL no_network:")
endif()
