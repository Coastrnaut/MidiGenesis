# Quickstart: MG-1048

Through the token wrappers: build `mg_oracle_stats_methods`, `mg_core_tests`, `midigenesis_studio_core`; then
`ctest --preset agent-ninja-release -R "^(oracle\.stats_(methods_contract|bootstrap_mc)|governance\.r6_stats_parity(_native)?|governance\.oracle_independence)$" -j 4 --timeout 900`.

Expected: contract green with 2/2 mutations caught; Monte Carlo every bound within tolerance; native parity prints per
group `agree <n>, disagree 0` and the not-in-oracle list; Python leg Not Run on an unpinned CPython.
