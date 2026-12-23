# MG-4077: test run and planted faults

22 and 23 December 2026, Windows, Release. The programs were built from a local test branch: main, the lock features of the same day and switches for the
planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches. feat/locks-central was in
it at ae6205cfea, feat/locks-follow-up at df8baf8c6c. The composer workbench, the plan editor and the plan bridge were built and run again with
feat/locks-central at 10296d666f.

## Tests

The tests of quickstart.md, no switch.

| Test | Result | Seconds |
|---|---|---|
| `core.tempo_key_lock_warning` | passed | 0.54 |
| `test_refused_edit_told` | passed | 35.51 |
| `test_tempo_key_lock_warning` | passed | 3.77 |

## Planted faults

Each fault was switched on for one run of the tests that have to catch it, and was off again afterwards. "Rows" are the data rows of a
test function that failed; the first failing assertion is quoted.

| Fault | What is changed | For | What failed | First failing assertion |
|---|---|---|---|---|
| 4077a | `StudioDocument::apply` does not compare the song after the question | AC-1 | `songChangesBehindTheQuestion` | '!doc.apply("tempo", faster, &err)' was false |
| 4077a | the same | AC-1 | `anotherWriterBehindTheQuestion` | 'told.contains("while you were asked")' was false (Key change to D major at bar 2 (one undo step).) |
| 3931a | `StudioDocument::apply` does not ask the lock rule first | AC-2 | `refusedWithoutAQuestion` | '!shown->apply("tempo", [](Composition& c) { c.timeMap.setTempo(2 * kBar, 140.0); return okStatus(); }, &err)' was false |
| 3931a | the same | AC-2 | `everyWayAgainstEveryLock` (12 rows: layered roll, locked section; expression lane, locked section; expression lane, locked region; generator browser, locked section; ...) | '!a.code.isEmpty() && !b.code.isEmpty()' was false |
| 3931a | the same | AC-2 | `undoInPassage` (2 rows: section; region) | '!doc.undoScoped(scope, &why)' was false |
| 3931a | the same | AC-2 | `lockStepsAlone` | '!doc->apply("both", [&](Composition& c) { setLock(c, k, 1, false); if (k == LockKind::Chord) c.chords[kEditBar].symbol = "Am"; else c.tracks[1].notes[kEditBar * 3].pitch += 1; return okStatus(); }, &why)' was false (track) |
| 3931a | the same | AC-2 | `restOfALockedTrack` (2 rows: classic song; song folder, stored after 500 ms) | '!done' was false (name) |
| 3931a | the same | AC-2 | `lockedChordAndValidNote` | 'told.startsWith("Not committed: ") && told.contains("Chorus")' was false (Change chord 'C' to 'Dm' (one undo step).) |
| 3931a | the same | AC-2 | `changedKeyOverLocks` | 'told.startsWith("Not committed: ") && told.contains("Chorus")' was false (Key change to D major at bar 2 (one undo step).) |
| 4077c | every edit counts as one that makes region locks unreadable | AC-3 | `tempo_key_lock_warning_check.cpp` | toJson(bad).dump() != toJson(badNote).dump() && orch::tempoKeyLockWarning(bad, badNote).empty() (line 117) |
| 3934d | the main window does not ask before a tempo, metre or key change over locks | AC-2 | `changedKeyOverLocks` | Actual (answer.boxes): 0; Expected (1) : 1 |
| 3934d | the same | AC-2 | `anotherWriterBehindTheQuestion` | Actual (yes.boxes): 0; Expected (1) : 1 |

## The wide run

350 tests that load a song or use locks ran in the shared build of batch Q at 8aff65a9b8 on 22 December. 336 passed. Twelve of the 14 failures are
tests that were corrected afterwards on this branch or on feat/locks-follow-up: that build holds an older state of both. With the corrections these
twelve pass in the local build. The other two belong to other features: `backlog.mg4053.ac03_apply_rule_core` (an old test, corrected on the branch
of MG-4053) and `gui.zoom_frame_budget` (time per picture: at best 35.24 ms
in the wide run where 33 ms are allowed, on a machine at full load; a run of this test alone was still to come when this was written).
