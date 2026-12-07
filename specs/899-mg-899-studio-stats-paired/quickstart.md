# Quickstart: `studio stats paired` (MG-899)

1. Build: the agent Ninja Release preset through the build token.
2. `midigenesis_studio_core studio stats paired --params '{"diffs":[0.4,-0.1,0.7,0.2,0.0,0.5]}' --hl --tost-margin 0.5 --json`
   -> ok, method wilcoxon_signed_rank_exact, hl and tost rows.
3. `... --test permutation --alternative greater --json` -> exit 2.
4. `ctest --preset agent-ninja-release -R "^(core\.r7_stats_paired|cli\.r7_stats_paired|governance\.r6_stats_parity)$"`
   -> all pass (reference cases, captures with key presence, field-by-field parity with stats.py).
