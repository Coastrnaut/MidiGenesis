# Round 3 documentation guides (MG-575..MG-577). Included from tests/CMakeLists.txt inside the Python3_FOUND guard.
# Offline, text-only (no Qt, no build outputs), so they run in every preset.

# MG-575: AI composer guide - every source fact (file, symbol, test, error code), backticked path, link and ADR
# reference resolves; no blanket retention claims, secrets or excluded wording.
add_test(NAME docs.guide_ai_composer COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/guide_facts_check.py" --guide ai-composer)
set_tests_properties(docs.guide_ai_composer PROPERTIES PASS_REGULAR_EXPRESSION "guide facts ai-composer: OK \\([0-9]+ facts")
# MG-576: privacy and security guide - source facts plus threat-model alignment (every cited test is a register test
# of that threat; every Round 3 register threat has a row) and no unqualified retention promises.
add_test(NAME docs.guide_privacy_security COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/guide_facts_check.py" --guide privacy-security)
set_tests_properties(docs.guide_privacy_security PROPERTIES PASS_REGULAR_EXPRESSION "guide facts privacy-security: OK \\([0-9]+ facts")
# MG-577: developer architecture guide - source facts, a dependency-rules table equal to the architecture checker's
# rule file (kind and ADR per rule), and an ADR index linking every ADR file.
add_test(NAME docs.guide_developer_architecture COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/guide_facts_check.py" --guide developer-architecture)
set_tests_properties(docs.guide_developer_architecture PROPERTIES PASS_REGULAR_EXPRESSION "guide facts developer-architecture: OK \\([0-9]+ facts")
# Negative self-test over every registered guide: each seeded defect class must be detected.
add_test(NAME docs.guide_facts_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/guide_facts_check.py" --self-test)
set_tests_properties(docs.guide_facts_negative PROPERTIES PASS_REGULAR_EXPRESSION "guide facts selftest: all [0-9]+ defects detected")
