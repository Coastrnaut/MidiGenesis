# Converge: MG-3382

From reading, 2026-12-23. The code and tests passed the compiler's syntax check only. Nothing is built or run, so every task and
checklist box is open and no row below counts as passed.

| Item | Code | Test |
|---|---|---|
| FR-001, US1/AC1 | src/analysis/originality_screen.cpp:720 | tests/core_standalone/screen_modes_check.cpp:958 |
| FR-002, US1/AC2, AC4, AC5, AC6, SC-001, SC-005 | src/analysis/originality_screen.cpp:231 | tests/core_standalone/screen_modes_check.cpp:960, 970, 990, 1000 |
| US1/AC3, SC-003 | src/analysis/originality_spans.cpp:385 | tests/core_standalone/screen_modes_check.cpp:976 |
| FR-003 | src/analysis/originality_spans.cpp:379, 392 | tests/core_standalone/screen_modes_check.cpp:981, 1028 |
| FR-004 | src/analysis/originality_screen.cpp:215 | tests/core_standalone/screen_modes_check.cpp:968, 987, 992, 1002 |
| US2/AC1, SC-002 | src/analysis/originality_spans.cpp:381 | tests/core_standalone/screen_modes_check.cpp:1022 |
| FR-005 | src/analysis/originality_screen.cpp:720 (added after the outcome) | tests/core_standalone/screen_modes_check.cpp:999 |
| FR-006, SC-004 | only the combined branch adds the key | tests/core_standalone/screen_modes_check.cpp:974; the stored goldens of cli.r6_studio_screen and core.r6_screen |
| FR-007 | no file is written, no clock or network in the change | tests/core_standalone/screen_modes_check.cpp:973 |
| FR-008 | src/cli/studio/studio_screen.cpp:178; docs/cli/README.md:4493 | governance.r6_studio_catalog_docs after the catalogs are regenerated |
| SC-006 | src/analysis/originality_screen.cpp:215 | tests/core_standalone/screen_labels_cli_check.cpp:108 |

## Open

- The build, the tests, each planted fault once, the regenerated command and tool catalogs.
