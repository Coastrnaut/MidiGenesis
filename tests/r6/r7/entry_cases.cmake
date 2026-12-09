# MG-978/MG-979 (Round 7 HD): product-free shared code of the fixture-fed entry tests (tests/r6/eNN/test_eNN.cpp),
# see entry_cases.h. Links only mg_test_harness; converted programs link it through `ALLOW_LINKS r7_entry_cases` so
# governance.r7_test_oracle_allowlist sees it. Included by tests/r6/experiments.cmake.
if(NOT TARGET r7_entry_cases)
    add_library(r7_entry_cases STATIC "${CMAKE_CURRENT_LIST_DIR}/entry_cases.cpp")
    set_target_properties(r7_entry_cases PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_include_directories(r7_entry_cases PUBLIC "${CMAKE_CURRENT_LIST_DIR}" "${PROJECT_SOURCE_DIR}/tests/support")
    target_link_libraries(r7_entry_cases PUBLIC mg_test_harness)
    mg_apply_flags(r7_entry_cases)
    # Recorded inputs (owner 2026-12-09): each tests/r6/eNN/recorded.tar.gz is checked against
    # tests/r6/recorded-archives.json and extracted into the build tree only; the tests read it from there.
    include("${CMAKE_CURRENT_LIST_DIR}/recorded_archives.cmake")
    mg_r6_recorded_extract_all(ROOT "${PROJECT_SOURCE_DIR}" BINARY_DIR "${CMAKE_BINARY_DIR}")
    target_compile_definitions(r7_entry_cases PRIVATE "MG_R6_RECORDED_ROOT=\"${CMAKE_BINARY_DIR}/r6-recorded\"")
endif()
# Common arguments: mg_evidence, the source root (development inputs) and the retained Python (residual files).
set(_mg_r7e_args --evidence "$<TARGET_FILE:mg_evidence>" --src "${PROJECT_SOURCE_DIR}" --python "${Python3_EXECUTABLE}")
