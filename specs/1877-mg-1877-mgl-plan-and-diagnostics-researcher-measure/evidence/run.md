# MG-1877 run evidence (slot 6, 2026-12-22, at e963a3f199)

AC-4: `studio stats` association estimates carry n_high and n_low (capture association-auc.json: 4 and 5).
AC-2 is already met by MG-1255/MG-3103 (no change).
Tests: cli.compare_states_n, cli.r7_stats_association, governance.r6_test_honesty, governance.interface_index: passed.
Planted fault caught: compare_states_n.cmake fails when either count is missing or differs from the recount.
Shared files: src/cli/studio/studio_stats.cpp (slot 3 area, two fields), tests/cli/CMakeLists.txt.
