# MG-1877 run evidence (slot 6, 2026-12-22, at e963a3f199)

AC-4: `studio stats` association estimates carry n_high and n_low (capture association-auc.json: 4 and 5).
AC-2 is already met by MG-1255/MG-3103 (no change).
Tests: cli.compare_states_n, cli.r7_stats_association, governance.r6_test_honesty, governance.interface_index: passed.
Planted fault caught: compare_states_n.cmake fails on a copy of a real result with n_high and n_low removed; both studio hosts checked (5 against 3 values, a non-numeric entry not counted, an empty set n 0).
Shared files: src/cli/studio/studio_stats.cpp (slot 3 area, two fields), tests/cli/CMakeLists.txt.
FR-004 parity: core.r6_stats_parity_reference, governance.r6_stats_parity, governance.r6_stats_parity_native, governance.r6_oracle_stats_parity passed.
