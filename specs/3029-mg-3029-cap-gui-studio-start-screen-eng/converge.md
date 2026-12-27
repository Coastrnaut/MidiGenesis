# Converge MG-3029
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Finding: the feature was specified ahead (specify..tasks, analyze; tasks T001-T013 all open) but not implemented at
fc642405e1. No source under src/, include/ or tests/ contains "Revise this song", "Select a recent song to revise it.",
MG-3029 or cap_3029; no test matching `backlog.cap_3029.*` is registered in ctest-fc64-names.tsv. The existing start
screen (MG-585) and the helper panels are unchanged by this id.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | not reached: no revise choice or "New song from a brief" heading on the start screen | not in the gate (no backlog.cap_3029.*) | "New song from a brief", "Revise this song", "Select a recent song to revise it.": absent | missing |
| FR-002 | not reached: no last-selected-draft record or revise mode | not in the gate | "Revising <song> (draft <name>)": absent | missing |
| FR-003 | not reached | not in the gate | - | missing |
| FR-004 | not reached | not in the gate | - | missing |
| FR-005 | not reached ("New song instead" absent) | not in the gate | "New song instead": absent | missing |
| FR-006 | not reached: helpers not tied to the selected draft by this id | not in the gate | "The draft changed; prepare again", "Sending on draft <old>; switches to <new> when done": absent | missing |
| FR-007 | nothing changed, so stored songs replay as before; no test of this id | not in the gate | - | missing (check) |
| FR-008 | no checker | not in the gate | - | missing |
| FR-009 | test rule; no tests exist | not in the gate | - | missing |
| FR-010 | Alt+R not added; keyboard.md not changed | not in the gate | - | missing |
| SC-001 | not reached | not in the gate | - | missing |
| SC-002 | not measured | not in the gate | - | missing |
| SC-003 | not reached | not in the gate | - | missing |
| SC-004 | no planted runs | not in the gate | - | missing |

## Gaps
1. FR-001..FR-010 and SC-001..SC-004: nothing of the feature is implemented or registered at fc642405e1 (both the
   proposed 3029a helpers-read-the-selected-draft part and the 3029b start-screen revise part).
