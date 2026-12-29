# Converge: MG-4986

Record of the speckit-converge run of 2026-12-28 (T010) on feat/small-finishes-g13, by the agent that wrote the branch; an outside reader
still has to confirm it. The program was read, nothing was built or run. "Gate 12" is MG-1807 run 20261228T161514Z at c7e3200f22: it
shows the tests as they were there; `noActiveTrackInFront` was
added later and has only passed a syntax check.

## Result

Converged: no findings, so tasks.md was left unchanged. No new text that a person sees: the commands' own texts are kept, with the name of the track they now take.
Checked: FR-001 to FR-006, SC-001 to SC-003, the scenarios of US1 and US2, the edge cases, the contract and the four design points of the plan. Constitution I to VII: no conflict (GUI only, mg_core untouched, nothing is sent). No code beyond the spec was found.

## Requirements

| Item | Where | Test | State |
|---|---|---|---|
| FR-001 | src/gui/studio_shell.cpp:632-633 and `frontRollTrack` (:2347): the shown roll tab, else the one shown last, the layered roll at start; src/gui/mainwindow.cpp:3192 `activeTrackInFront`: the single-track roll without a shell | `otherTabUsesLastRollTab` | in the program; green in gate 12 |
| FR-002 | src/gui/mainwindow.cpp: Merge :1218, Private parts :1275, Record arm :1374, Mark hook :3200, extension :3449, Regenerate selection :3474; each reads the track once | `layeredTabUsesLayeredTrack`, `armKeepsTrackAfterSwitch`, `lockedLayeredTrackRefused` | in the program; green in gate 12, the check of the status line came later (T003) |
| FR-003 | the same six places with the single-track tab in front | `singleTabUsesSingleTrack` | in the program; green in gate 12 |
| FR-004 | `frontRollTrack` answers 0 and never asks the other roll | `noTrackInFront`, `noActiveTrackInFront` | in the program; the second needs a log (T008) |
| FR-005 | no text was added or changed | the status texts in the cases above | by reading |
| FR-006 | plants 01 to 06, and 07 and 08 as extras, in MidiGenesis-tmp/spec-handover | T006 | written, not run |

The other readers of the single-track roll's track in src/gui/mainwindow.cpp (:809 transport line, :852 its key strip, :898-900 first track
and session view) are the ones the spec leaves out.

## Open items

- T003 (red on the old code): the exact code is named in the task; not run.
- T006: the plants wait for the owner's yes.
