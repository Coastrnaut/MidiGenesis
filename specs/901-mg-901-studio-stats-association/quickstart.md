# Quickstart: `studio stats association` (MG-901)

Build Release through the build token, then from the slot root (B = build/windows-msvc-ninja/Release):

1. `ctest --preset agent-ninja-release -R r7_stats_association`: core (reference files of spearman, kendall_tau_b,
   icc_oneway, mann_whitney_auc, cohen_kappa, cluster_mean_t) and cli (captures, key presence, refusals) pass.
2. `ctest --preset agent-ninja-release -R r6_stats_parity`: the OK line counts the association values equal to stats.py.
3. By hand: `QT_QPA_PLATFORM=offscreen $B/midigenesis_studio_core.exe studio stats association --params
   '{"method": "kendall", "x": [1, 2, 2, 4], "y": [1, 3, 2, 4]}' --json`.
4. Refusal: `--params '{"method": "kappa", "rater1": [1, "a"], "rater2": [1, 2]}'` exits 2.
