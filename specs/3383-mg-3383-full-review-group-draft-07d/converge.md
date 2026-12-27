# Outside converge: MG-3383

date 2026-12-24
commit fc642405e1
batch batch-00
outcome converged (0 gaps)

OS = src/analysis/originality_screen.cpp; SM = tests/core_standalone/screen_modes_check.cpp (core.screen_common_label,
tests/screen_modes_core.cmake:7-9); SL = tests/core_standalone/screen_labels_cli_check.cpp (cli.screen_common_label,
tests/screen_modes_core.cmake:18-20). Entry points: CLI `studio screen` (src/cli/studio/studio_screen.cpp:238 row ->
cmdScreen :133 -> analysis::originalityScreenJson :159 -> OS:339 -> row loop OS:570 classificationJson OS:266); MCP
`score.screen` (src/mcp/tools/inspection_tools.cpp:665 -> screen :486 -> originalityScreenJson).

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 classification per row with a background | entry chain -> OS:570 (only when weighted) -> OS:278 label | core.screen_common_label; tier_gate; Passed; cli.screen_common_label; tier_gate; Passed | labels common_pattern / near_copy / no_hit; checked (SM:1098, :1115, :1135; SL:143-151) | no |
| FR-002 common_share | OS:279 | core.screen_common_label; Passed (SM:1098 share 1, SM:1125 share 0.8) | none | no |
| FR-003 sources (hit rows, at most 8, dropped count) | OS:281-287 | core.screen_common_label; Passed (SM:1100, SM:1153 8 + 2 dropped); cli.screen_common_label; Passed (SL:143-144) | source labels checked | no |
| FR-004 hit, outcome, order unchanged | OS:570 reads the final flags, sets none | core.screen_common_label; Passed (SM:1077) | none | no |
| FR-005 no background: byte-identical | OS:570 `if (weighted)` | cli.r6_studio_screen; tier_gate; Passed (golden tests/fixtures/r6_screen/golden_screen.json); core.r6_screen; Passed; SL:156 no key | none | no |
| FR-006 rule text | OS:255-257 | core.screen_common_label; Passed (SM:1103-1104 word for word) | "common = held by at least 2 background pieces; common_pattern when at least 0.8 ..."; checked | no |
| FR-007 read-only, offline, deterministic | n/a (no file, clock or network in OS classification); SM:1085 rerun | core.screen_common_label; Passed | none | no |
| FR-008 output description and page | src/cli/studio/studio_screen.cpp:217 (matches description names classification); docs/cli/README.md:4708 (background list, three labels, "the numbers 2 and 0.8 are not calibrated") | governance.r6_studio_catalog_docs; generated-staleness,tier_fast,tier_gate; Passed; governance.interface_index; Passed | page text present; checked for catalogue agreement only, wording by reading | no |
| SC-001 blues fixture: common_pattern, 3 sources | SM common_label | core.screen_common_label; Passed | as FR-001 | no |
| SC-002 distinctive motif near_copy; planted fault fails | SM:1115 (planted fault is a patch outside the repo, per plan) | core.screen_common_label; Passed | none | no |
| SC-003 hit flags/outcome equal with and without background | SM:1077 | core.screen_common_label; Passed | none | no |
| SC-004 golden byte-identical | as FR-005 | cli.r6_studio_screen; tier_gate; Passed | none | no |
| SC-005 labels on the person's way | `studio screen` in process (SL) | cli.screen_common_label; tier_gate; Passed | as FR-001 | no |
| SC-006 description and README name list, labels, uncalibrated | as FR-008 | governance.r6_studio_catalog_docs; Passed | as FR-008 | no |

## Gaps

None. Record notes: all tasks T001-T011 are still `[ ]` though the code and tests are on the gated commit and pass;
the author's converge below predates the build. The planted fault "any common sequence" is a patch outside the
repository (plan), so its failing run is not part of the gate. The ledger's lead note says the folder came "without
code" from feat/spec-ahead-9; the code is present at fc642405e1. tasks.md was left unchanged.

## Earlier converge (author's, kept)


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
