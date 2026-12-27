# Converge MG-2584
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Finding: the feature was specified ahead (specify..tasks, analyze) but not implemented at fc642405e1. Evidence:
src/shell/layout.cpp:71-72 still returns `{"dockTracks", "instrumentPreviewDock"}` for Arrange at Simple (no
`instrumentBrowserDock`, T005); src/gui/studio_shell.cpp has no size-policy change on page switch (T007); the Edit top row
has no overflow menu named "More actions" (the existing "More" button at src/gui/roll_resize_bar.cpp:103 is the roll's
tool menu, not the overflow of FR-003); no test named `backlog.r8_311.ac01..ac05`, `gui.studio_pages.saved_layouts` or
`gui.studio_pages.compare_views_named` is registered in ctest-fc64-names.tsv, and no source under src/, tests/ or include/
mentions MG-2584 or r8_311.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | not reached: Simple Arrange default lacks the browser (src/shell/layout.cpp:71-72) | not in the gate (no backlog.r8_311.ac01) | - | missing |
| FR-002 | not reached: no per-page size policy on page switch | not in the gate (no ac02/ac03) | - | missing |
| FR-003 | not reached: no overflow of the Edit top row | not in the gate (no ac04) | "More actions": absent | missing |
| FR-004 | not reached: no header elision in TrackPanel | not in the gate (no ac05) | - | missing |
| FR-005 | existing MG-395 save/restore (layoutSettingKey, src/shell/layout.cpp:87-89) not checked as this feature asks | not in the gate (no gui.studio_pages.saved_layouts) | - | missing (check) |
| FR-006 | no named list of the nine Compare views | not in the gate (no gui.studio_pages.compare_views_named) | - | missing |
| FR-007 | holds today (no layout version change, nothing changed) | no test of this feature | - | missing (check) |
| FR-008 | nothing new to check | no test of this feature | - | missing (check) |
| FR-009 | test rule; no tests exist | not in the gate | - | missing |
| SC-001 | not reached | not in the gate | - | missing |
| SC-002 | not reached | not in the gate | - | missing |
| SC-003 | not reached | not in the gate | - | missing |
| SC-004 | not reached | not in the gate | - | missing |
| SC-005 | not measured | not in the gate | - | missing |
| SC-006 | not measured | not in the gate | - | missing |

## Gaps
1. FR-001..FR-009 and SC-001..SC-006: nothing of the feature is implemented or registered at fc642405e1; tasks T001-T017
   are all open. The ledger note "built and gated at fc642405e1" (if present for this id) is not borne out by the code.
