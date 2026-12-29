# Converge, 2026-12-28 (by the author)

One gap was found and closed: nothing checked what the real commands say after a stop (T013). T011 (Windows and Linux) is the
lead's gate. No other work is missing in the code.

| Requirement | Where |
|---|---|
| FR-001, FR-002 | `savePlanAndProject`; `cli.mg5271.project`, `.plan`; cases failedSaves |
| FR-003 | the note is written before the plan; case stops, after the note |
| FR-004, FR-005 | `loadProjectPair` in src/cli/mgl_cli.cpp; cases stops; `core.mg5271_killed_command` with the real commands |
| FR-006 | `stateOf`; case changedSince; the project of that save is kept |
| FR-007 | `finishUnfinishedSave`; case changedSince, another plan; case stops, the next save |
| FR-008 | `PairLock`, from the reading to the saving; cases twoPrograms, waitsWithReading |
| FR-009, SC-004 | `cli.mg5271.whole`; the existing tests, unchanged |
| FR-010 | `cli.mg5271.same`; case capitals; `checkPairNames` |
| SC-001, SC-002 | red-f1f396e88e.txt: 20 of 20 split; green-macos.txt: 0 of 20 |
| SC-003 | every failure case compares message and files |

Changed beside the plan: tests/core_standalone/locks_before_saving_check.cpp and its list, because the two commands no longer call
`saveProject` themselves (T012).

After the outside reading of `dbbe452e71`: T014 to T019 are done, T020 is written and waits for Windows. Two things the reading named
have no test: the message "both files are new" when the disk doesn't confirm, and a lost edit of the plan in the moment in which it
is put back.
