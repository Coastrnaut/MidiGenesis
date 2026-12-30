# Converge (first look, the builder's own): MG-5324

2026-12-29, branch feat/g17-replay-velocity at 2c362d6e1a. By reading only: nothing was built or run on this branch.

"Core" is `core.release_velocity_round_trip`, "window" is `test_layered_roll_clipboard`.

| Item | Where | Test | State |
|---|---|---|---|
| FR-001 | `copyNotes` and `pasteEdit` in src/pianoroll/clipboard.cpp, `addCreations` in src/pianoroll/edit.cpp | core (three modes, cut, other song), window (paste, cut) | written, not run |
| FR-002 | the same, through `duplicateEdit` | core (duplicate, copy of a copy), window | written, not run |
| FR-003 | src/arrange/section_edit.cpp (unchanged) | core (section duplicate) | written, not run |
| FR-004 | unchanged code | core (every case is saved, opened and exported) | written, not run |
| FR-005 | 0 as the value when not given | core (song without values, content without the field) | written, not run |
| FR-006 | `validateCreate` in src/pianoroll/edit.cpp | core (-1, 128, 1, 127) | written, not run |
| FR-007 | unchanged code | core (undo of every step, locked track), window (undo) | written, not run |
| FR-008 | no writer, fixture or golden song in the diff | core (eight stored values); read in the diff | holds by reading |
| FR-009 | specs/3556-mg-3556-release-velocity-kept/amendments/001.md | read | done |

Expected on the test commit (ba602ff559): both tests fail at the first duplicate. SC-004 is read from the logs of these two commits.

Open: every box, for a reader or a log (T012 first), and an outside converge. Gaps found: none, so no task was added.
