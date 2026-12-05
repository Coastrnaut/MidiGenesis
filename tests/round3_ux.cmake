# Round 3 UX and design-system document checks (MG-309..MG-313). Included from tests/CMakeLists.txt inside the
# Python3_FOUND guard. Offline, text-only (no Qt), so they run in every preset including core-only.

# MG-309: capability map (no orphaned studio feature) and its negative self-test.
add_test(NAME ux.capability_map COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/ux_capability_check.py")
set_tests_properties(ux.capability_map PROPERTIES PASS_REGULAR_EXPRESSION "capability map: [0-9]+ mapped, [0-9]+ extracted, 0 orphans, 0 stale, 0 defects")
add_test(NAME ux.capability_map_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ux_capability_check.py")

# MG-310: glossary, label consistency across docs/lab/engineering/rounds/round3/ux and sample workflows; negative self-test.
add_test(NAME ux.glossary COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/ux_glossary_check.py")
set_tests_properties(ux.glossary PROPERTIES PASS_REGULAR_EXPRESSION "glossary: 17/17 terms, [0-9]+ workflows, [0-9]+ files scanned, 0 defects")
add_test(NAME ux.glossary_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ux_glossary_check.py")

# MG-311 ux.wireframes(_negative) and MG-312 design.tokens(_negative): mg_repo_check ux-wireframes / design-tokens,
# tests/repo_check/batches/r6-269.cmake (MG-845).

# MG-313: error and trust language (four-part messages, claim rules against declared state); negative self-test.
add_test(NAME ux.trust_language COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/ux_trust_check.py" check)
set_tests_properties(ux.trust_language PROPERTIES PASS_REGULAR_EXPRESSION "trust language: [0-9]+ labels, [0-9]+ messages, 0 defects")
add_test(NAME ux.trust_language_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ux_trust_check.py")

# MG-314 ux.usability_baseline_negative: mg_repo_check ux-baseline --self-test, tests/repo_check/batches/r6-269.cmake (MG-845).
