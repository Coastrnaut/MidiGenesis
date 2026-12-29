# Converge: MG-4489

Record of the speckit-converge run of 2026-12-28 (T017) on feat/small-finishes-g13, by the agent that wrote the branch; an outside reader
still has to confirm it. The program was read, nothing was built or run. "Gate 12" is MG-1807 run 20261228T161514Z at c7e3200f22: it
shows the tests as they were there. Today's changes of the test (keys instead of calls, the strip's own
key, four kinds of press in `keyChangesNothing`) have only passed a syntax check.

## Result

Converged: no findings, so tasks.md was left unchanged. No new text that a person sees: the change alters only which instrument and channel a key sounds with.
Checked: FR-001 to FR-008, SC-001 to SC-004, the scenarios of US1 to US3, the edge cases and the five design points of the plan. Constitution I to VII: no conflict (GUI only, mg_core untouched, nothing is sent). No code beyond the spec was found.

## Requirements

| Item | Where | Test | State |
|---|---|---|---|
| FR-001 | src/gui/studio_shell.cpp:575: the shell's one `TransportAuditionOutput` asks `rollEditor_->layers().active()` at each press; the keyboard, the drag sound and the velocity lane share it | `layeredKeyUsesLayeredTrack`, `dragSoundUsesLayeredTrack`, `velocityLaneUsesLayeredTrack` | in the program; green in gate 12 |
| FR-002 | src/gui/mainwindow.cpp:851: the auditioner's own question stays `roll_->track()`; the strip names no track | `singleStripKeepsItsTrack` | in the program; the case that presses the strip hasn't run yet |
| FR-003 | `KeyAuditioner::press` with track 0: `noteComposition` keeps piano on channel 0 | `noActiveTrackIsPiano`, `removedTrackIsNotHeard` | in the program; needs a log (T012) |
| FR-004 | the track's own channel goes into the sound | `drumTrackGivesDrums` | in the program; green in gate 12 |
| FR-005 | `KeyAuditioner::press`: the held key counts as the same only for the same track | `otherTrackRetriggers` | in the program; green in gate 12 |
| FR-006 | the sound is a separate one-note composition; the song isn't touched | `keyChangesNothing` | in the program; the wider case hasn't run yet |
| FR-007 | the test uses the shell's roll, keyboard, lane and the strip in the main window | all cases | by reading |
| FR-008 | plants 01, 02 and 03 in MidiGenesis-tmp/spec-handover | T009, T011, T012 | written, not run |

## Open items

- T003 (red on the old code) and T016 (without MG-4519): the exact code is named in the tasks; not run.
- T009 and T011: the plants wait for the owner's yes. Plant 02 was written anew today, because the include lines around it had moved.
- T002, T010, T012 and T014 need a log of the test as it is now.
