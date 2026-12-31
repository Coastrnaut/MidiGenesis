# Converge: MG-4519

Record of the speckit-converge run of 2026-12-28 (T015) on feat/small-finishes-g13, by the agent that wrote the branch; an outside reader
still has to confirm it. The program was read, nothing was built or run. "Gate 12" is MG-1807 run 20261228T161514Z at c7e3200f22: it
shows the tests as they were there. What was added since (the checked range,
the selected notes, the finding and the view steps in `movesAddNoUndo`, the Name field of T017) has only passed a syntax check.

## Result

Converged: no findings, so tasks.md was left unchanged. No new text that a person sees: existing fields and marks show another track.
Checked: FR-001 to FR-009, the success criteria, the scenarios of US1 to US3, the edge cases, the table of contracts/follow-roll-track.md point 3 and
the six design points of the plan. Constitution I to VII: no conflict (GUI only, mg_core untouched, nothing is sent). No code beyond the spec was found.

## Requirements

| Item | Where | Test | State |
|---|---|---|---|
| FR-001 | src/gui/studio_shell.cpp:613-614: both rolls' `activeTrackChanged` go to `followRollTrack` | `layeredMoveFollows`, `singleMoveFollows` | in the program; green in gate 12 |
| FR-002 | `followRollTrack` moves the shared selection and the Tracks row; src/gui/context_inspector.cpp `refresh` takes the name from the active track (T017) | the two above, `renameAndLockActOnNewTrack`, `rangeAndNotesKept` | in the program; T017 hasn't run yet |
| FR-003 | `followRollTrack`: a selected track only becomes active, another one is selected alone | `shiftSelectionKept` | in the program; green in gate 12 |
| FR-004 | `followRollTrack` sets no range and no notes, and returns for no track; notes: `LayeredRollWidget::setEditScope` | `rangeAndNotesKept`, `selectedNotesFollowTheRoll`, `removedActiveTrackLeavesSelection` | in the program; the first two haven't run in their present form |
| FR-005 | src/gui/studio_shell.cpp:2610 (view back and forward) and :2655 (finding) | `backForwardAndFindingFollow` | in the program; green in gate 12 |
| FR-006 | the editor's `activeTrackShown` isn't connected | `songOpenSelectsNothingNew` | in the program; green in gate 12 |
| FR-007 | src/gui/aux_window.cpp: the second window's roll isn't connected | `auxWindowOnlyMovesItself` | in the program; green in gate 12 |
| FR-008 | the selection isn't part of the song | `movesAddNoUndo` | in the program; the wider case hasn't run yet |
| FR-009 | plants 01, 02 and 03 in MidiGenesis-tmp/spec-handover | T008, T010 | written, not run |

## Open items

- T003 (red on the old code), T013 (without the other change) and T017 (red and green): the exact code is named in the tasks; not run.
- T008 and T010: the plants wait for the owner's yes.
- Known effect of T017: a name typed but not applied, in a field without the cursor, is replaced at the next refresh also while notes or
  bars are shown, as it already was without them.
