# Quickstart: MG-2546

Build `mg_core_tests` through the build token; run through the test token
`ctest --preset agent-ninja-release -R "^backlog\.r8_273\.ac01$|^core\.(preference_feedback|variant_ranking|revision_request|comparison_journey_standalone|preference_loop)$"`.
Expected: `section_preference_check: OK` and the MG-504 readers unchanged.
