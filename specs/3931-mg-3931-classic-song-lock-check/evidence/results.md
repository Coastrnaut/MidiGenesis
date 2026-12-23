# MG-3931: test run and planted faults

22 December 2026, Windows, Release. The programs were built from a local test branch: main, the lock features of the same day and switches for the
planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches. feat/locks-central was in
it at ae6205cfea, feat/locks-follow-up at df8baf8c6c.

## Tests

The tests of quickstart.md, no switch.

| Test | Result | Seconds |
|---|---|---|
| `core.lock_rule` | passed | 0.69 |
| `core.locked_bars_workspace` | passed | 0.60 |
| `core.section_lock_notes` | passed | 0.39 |
| `core.workspace_service_standalone` | passed | 1.06 |
| `test_classic_lock_rule` | passed | 17.57 |
| `test_tempo_key_lock_warning` | passed | 3.77 |

## Planted faults

Each fault was switched on for one run of the tests that have to catch it, and was off again afterwards. "Rows" are the data rows of a
test function that failed; the first failing assertion is quoted.

| Fault | What is changed | For | What failed | First failing assertion |
|---|---|---|---|---|
| 3931a | `StudioDocument::apply` does not ask the lock rule | AC-1 | `refusedWithoutAQuestion` | '!shown->apply("tempo", [](Composition& c) { c.timeMap.setTempo(2 * kBar, 140.0); return okStatus(); }, &err)' was false |
| 3931a | the same | AC-1 | `everyWayAgainstEveryLock` (12 rows: layered roll, locked section; expression lane, locked section; expression lane, locked region; generator browser, locked section; ...) | '!a.code.isEmpty() && !b.code.isEmpty()' was false |
| 3931a | the same | AC-1 | `undoInPassage` (2 rows: section; region) | '!doc.undoScoped(scope, &why)' was false |
| 3931a | the same | AC-1 | `lockStepsAlone` | '!doc->apply("both", [&](Composition& c) { setLock(c, k, 1, false); if (k == LockKind::Chord) c.chords[kEditBar].symbol = "Am"; else c.tracks[1].notes[kEditBar * 3].pitch += 1; return okStatus(); }, &why)' was false (track) |
| 3931a | the same | AC-1 | `restOfALockedTrack` (2 rows: classic song; song folder, stored after 500 ms) | '!done' was false (name) |
| 3931a | the same | AC-1 | `lockedChordAndValidNote` | 'told.startsWith("Not committed: ") && told.contains("Chorus")' was false (Change chord 'C' to 'Dm' (one undo step).) |
| 3931a | the same | AC-1 | `changedKeyOverLocks` | 'told.startsWith("Not committed: ") && told.contains("Chorus")' was false (Key change to D major at bar 2 (one undo step).) |
| 3931b | `StudioDocument::approve` stores a classic song although the approval rule refuses it | AC-2 | `everyWayAgainstEveryLock` (2 rows: register planner, locked section; register planner, locked region) | '!a.code.isEmpty() && !b.code.isEmpty()' was false |
| 3931b | the same | AC-2 | `approval` | '!doc->approve(changed, doc->revisionToken(), "approve", &why)' was false |
| 3931c | the comparison loads its two songs like an edit, with the lock rule | AC-3 | `comparingSongsWithDifferentLocks` | 'panel.afterView()->axisEnd() > panel.beforeView()->axisEnd()' was false |
| 3931d | an earlier version is taken back by undo instead of as an edit that the rule judges | AC-4 | `undoInPassage` (2 rows: section; region) | '!doc.undoScoped(scope, &why)' was false |
