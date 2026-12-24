# Converge MG-2478
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Finding: nothing of this feature is in the code at fc642405e1. `ws::conflictAudition` is absent from
include/midigenesis/workspace/merge_conflicts.h and src/workspace/merge_conflicts.cpp; src/gui/merge_dialog.cpp (211
lines) has no audition controls, no `enableAudition`, `hearSelected`, `audition()` or `done(int)` override; the window's
merge action (src/gui/mainwindow.cpp:1107, `MergeDialog dlg(doc_, ...)`) calls no `enableAudition`; there is no
`StudioShell::cancelAuditions`. No test named `backlog.r8_205.ac01`, `backlog.r8_205.ac02` or
`core.workspace_merge_conflict_audition` is registered in ctest-fc64-names.tsv, and tests/gui/test_studio_merge.cpp has no
`isolatedAudition` or `noteByNoteMerge` slot. The existing merge path (MG-385) is reached from the window and tested by
`test_studio_merge` (tier_gate) and `gui.merge.stale_parts_shown` (tier_gate), but those cover MG-385, not this feature.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | not reached: merge action src/gui/mainwindow.cpp:1107 opens MergeDialog with no audition controls (src/gui/merge_dialog.cpp:36-94) | not in the gate (no backlog.r8_205.ac01 registered) | "Hear this conflict", "Play / pause", "Switch sides", "Stop", "Compare with base": absent from code; unchecked | missing |
| FR-002 | not reached: no conflictAudition in mg_core | not in the gate (no core.workspace_merge_conflict_audition) | - | missing |
| FR-003 | not reached: no loop/start-bar setup from the dialog | not in the gate | - | missing |
| FR-004 | not reached | not in the gate | "current"/"incoming"/"base", "(absent in <side>)": absent; unchecked | missing |
| FR-005 | not reached | not in the gate | "This conflict has no notes to hear.": absent; unchecked | missing |
| FR-006 | not reached (no audition exists; the MG-385 path writes only on Merge, merge_dialog.cpp:193) | not in the gate (no ac02) | - | missing |
| FR-007 | not reached (no cancel on row change, mergeNow or done) | not in the gate | - | missing |
| FR-008 | not reached (no note-by-note audition flow) | not in the gate (no ac02) | - | missing |
| FR-009 | no planted-fault record; tests absent | not in the gate | - | missing |
| SC-001 | not reached | not in the gate | - | missing |
| SC-002 | not reached | not in the gate | - | missing |
| SC-003 | not reached | not in the gate | - | missing |
| SC-004 | not reached | not in the gate | - | missing |

## Gaps
1. FR-001..FR-009 and SC-001..SC-004: the whole feature is missing at fc642405e1 (core conflictAudition, dialog controls,
   window wiring, StudioShell::cancelAuditions, both backlog.r8_205 tests and the core check). The ledger note "built and
   gated at fc642405e1 (gate 2)" is not borne out by the code; every task T001-T011 remains open.
