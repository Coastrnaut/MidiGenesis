# Quickstart: MG-1919

1. Build `midigenesis_studio_core midigenesis_ws mg_oracle_stats_methods mg_core_tests` (agent-ninja-release).
2. `midigenesis_studio_core studio stats paired --params '{"diffs":[0.4,-0.1,0.7,0.2,0.0,0.5]}' --json` -> result
   `rank_biserial` 0.8666666666666667; add `--zero-method pratt` -> `rank_biserial_pratt` 0.8.
3. `ctest --preset agent-ninja-release -R "^(cli\.r7_stats_paired|governance\.r6_stats_parity(_native)?|core\.r7_stats_paired)$"`
   all pass; the native parity output lists the rank_biserial rows and the planted row as flagged.
