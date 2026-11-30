# Round 3 UX and design-system document checks (MG-309..MG-313). Included from tests/CMakeLists.txt inside the
# Python3_FOUND guard. Offline, text-only (no Qt), so they run in every preset including core-only.

# MG-309: capability map (no orphaned studio feature) and its negative self-test.
add_test(NAME ux.capability_map COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/ux_capability_check.py")
set_tests_properties(ux.capability_map PROPERTIES PASS_REGULAR_EXPRESSION "capability map: [0-9]+ mapped, [0-9]+ extracted, 0 orphans, 0 stale, 0 defects")
add_test(NAME ux.capability_map_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ux_capability_check.py")

# MG-310: glossary, label consistency across docs/round3/ux and sample workflows; negative self-test.
add_test(NAME ux.glossary COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/ux_glossary_check.py")
set_tests_properties(ux.glossary PROPERTIES PASS_REGULAR_EXPRESSION "glossary: 17/17 terms, [0-9]+ workflows, [0-9]+ files scanned, 0 defects")
add_test(NAME ux.glossary_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ux_glossary_check.py")

# MG-311: conceptual wireframes (14 SVGs, labels, header, callouts, capability links, freshness); negative self-test.
add_test(NAME ux.wireframes COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/ux_wireframes.py" check)
set_tests_properties(ux.wireframes PROPERTIES PASS_REGULAR_EXPRESSION "wireframes: 14 SVGs, [0-9]+ annotations, 0 defects")
add_test(NAME ux.wireframes_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ux_wireframes.py")

