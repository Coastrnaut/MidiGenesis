# Quickstart: MG-3788

Build `mg_core_tests`, then run
`ctest --preset agent-ninja-release -R "^(backlog\.cap_0504\.ac04_exact_retrograde_palindrome|catalog\.(f10_metadata|f08_params|f09_matrix))$"`.
Expected: `palindrome_retrograde_check: OK`, snapshots fresh.
