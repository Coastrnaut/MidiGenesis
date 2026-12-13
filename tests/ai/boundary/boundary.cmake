# MG-1154: untrusted musical-text and tool-output boundary (CTest ai.untrusted_text_boundary). Included by
# tests/CMakeLists.txt, so CMAKE_CURRENT_SOURCE_DIR is tests/. Offline, in process, mock providers only, 0 USD; the
# free-text list and the planted fixtures are committed beside this file.
set(_mg1154_dir "${CMAKE_CURRENT_SOURCE_DIR}/ai/boundary")
mg_test_program(mg_core_tests untrusted_text_boundary_check "${_mg1154_dir}/untrusted_text_boundary_check.cpp")
target_link_libraries(untrusted_text_boundary_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(untrusted_text_boundary_check)

add_test(NAME ai.untrusted_text_boundary
    COMMAND mg_core_tests untrusted_text_boundary_check "${_mg1154_dir}/free-text-fields.tsv" "${_mg1154_dir}/fixtures"
            "${PROJECT_SOURCE_DIR}/docs/cli/schema" "${PROJECT_SOURCE_DIR}/tools/evidence/record-schemas.json"
            "${CMAKE_BINARY_DIR}/test-temp/ai.untrusted_text_boundary")
set_tests_properties(ai.untrusted_text_boundary PROPERTIES PASS_REGULAR_EXPRESSION "untrusted_text_boundary: OK" TIMEOUT 120
    LABELS ai)
