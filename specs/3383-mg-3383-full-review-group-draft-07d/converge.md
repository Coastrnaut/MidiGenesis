# Converge: MG-3383

From reading, 2026-12-23. The code and tests passed the compiler's syntax check only. Nothing is built or run, so every task and
checklist box is open and no row below counts as passed.

| Item | Code | Test |
|---|---|---|
| FR-001, FR-006 | src/analysis/originality_screen.cpp:265, 255 | tests/core_standalone/screen_modes_check.cpp:1088; tests/core_standalone/screen_labels_cli_check.cpp:131 |
| FR-002, US1/AC1, US2/AC1, SC-001, SC-002 | src/analysis/originality_screen.cpp:275, 465 | tests/core_standalone/screen_modes_check.cpp:1089, 1108 |
| US2/AC2 | src/analysis/originality_screen.cpp:279 | tests/core_standalone/screen_modes_check.cpp:1129 |
| US2/AC3 | src/analysis/originality_screen.cpp:277 | tests/core_standalone/screen_modes_check.cpp:1120 |
| FR-003 | src/analysis/originality_screen.cpp:281, 287 | tests/core_standalone/screen_modes_check.cpp:1147 |
| FR-004, US1/AC2, SC-003 | src/analysis/originality_screen.cpp:568 (reads the flags, sets none) | tests/core_standalone/screen_modes_check.cpp:1077 |
| FR-005, SC-004 | src/analysis/originality_screen.cpp:568 | tests/core_standalone/screen_modes_check.cpp:1082; the stored golden of core.r6_screen |
| Edge: combined mode | src/analysis/originality_screen.cpp:568 (after the final flags) | tests/core_standalone/screen_modes_check.cpp:1137 |
| FR-007 | no file is written, no clock or network in the change | tests/core_standalone/screen_modes_check.cpp:1085 |
| FR-008 | src/cli/studio/studio_screen.cpp:194; docs/cli/README.md:4493 | governance.r6_studio_catalog_docs after the catalogs are regenerated |
| SC-005 | src/analysis/originality_screen.cpp:265 | tests/core_standalone/screen_labels_cli_check.cpp:131 |

## Open

- The build, the tests, each planted fault once, the regenerated command and tool catalogs.
- The numbers 2 and 0.8 are not calibrated; the report and the page say so.
