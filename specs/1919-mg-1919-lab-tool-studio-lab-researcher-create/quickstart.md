# Quickstart: MG-1919

1. Build `midigenesis_studio_core midigenesis_ws mg_oracle_stats_methods mg_core_tests` (agent-ninja-release).
2. `midigenesis_studio_core studio stats paired --params '{"diffs":[0.4,-0.1,0.7,0.2,0.0,0.5]}' --json` -> result
   `rank_biserial` 0.8666666666666667; add `--zero-method pratt` -> `rank_biserial_pratt` 0.8.
3. `ctest --preset agent-ninja-release -R "^(cli\.r7_stats_paired|governance\.r6_stats_parity(_native)?|core\.r7_stats_paired)$"`
   all pass; the native parity output lists the rank_biserial rows and the planted row as flagged.

Result (2026-12-20, slot 6, Release Ninja build): the paired captures were re-recorded ("r7_stats_cli paired: OK (32 host
runs)"); the diff adds only `rank_biserial` / `rank_biserial_pratt` (paired-rb-ties 0.6, paired-rb-pratt 0.8).
cli.r7_stats_paired, core.r7_stats_paired, oracle.stats_methods_contract, governance.r6_stats_parity,
governance.r6_stats_parity_native, governance.interface_index (0 defects) and governance.r6_test_honesty passed. Native
parity rows rank_biserial/ties 0.6, one_zero_wilcox 0.8666666666666667 and one_zero_pratt 0.8 agree on all three legs;
the planted 0.5 is caught.
