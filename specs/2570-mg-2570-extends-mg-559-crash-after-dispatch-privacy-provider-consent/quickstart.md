# Quickstart: MG-2570

Build `mg_core_tests` through the build token, then:

    ctest --preset agent-ninja-release -R "^(backlog\.r8_297\.ac01|unit\.ai|test_ai|test_llm_client)$"

Expected: `mg2570_no_resend_check: OK` (6 failure kinds, 1 call each; repair cases 2 calls; planted loop refused).
