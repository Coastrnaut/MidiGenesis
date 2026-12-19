# Quickstart: proposal review guard (MG-1581)

Build `mg_core_tests` (build token), then `ctest --preset agent-ninja-release -R "^backlog\.cap_0208\."`.
Expected: four tests, each printing `proposal_review_check <mode>: OK`.
