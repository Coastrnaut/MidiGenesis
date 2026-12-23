# MG-1875 run evidence (slot 6, 2026-12-22, at e963a3f199)

plantVariedRepeat (transform_suite.h, kVariedRepeatVersion 1). Test core.r6_varied_repeat_levels: passed (fractions 0,
0.25, 0.5, 1 recounted independently; output hash and determinism; a label with varied_notes off by one is reported;
fractions -0.1, 1.1 and NaN refused with transform.bad_fraction; a one-section song gives transform.no_source).
Regressions: core.r6_construct_levels, core.r6_construct_levels_labels, evidence.r7_oracle_e32,
evidence.r8_e32_nonfinite, cli.r6_studio_c57_e32_routes: passed. research.r6_e32 is outside the agent preset's set
(not run here; the gate and CI run it). Shared files: include/midigenesis/analysis/transform_suite.h, tests/core/CMakeLists.txt.
