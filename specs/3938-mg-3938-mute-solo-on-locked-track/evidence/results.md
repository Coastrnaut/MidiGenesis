# MG-3938: test run and planted faults

22 December 2026, Windows, Release. The programs were built from a local test branch: main, the lock features of the same day and switches for the
planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches. feat/locks-central was in
it at ae6205cfea, feat/locks-follow-up at df8baf8c6c.

## Tests

The tests of quickstart.md, no switch.

| Test | Result | Seconds |
|---|---|---|
| `core.lock_rule` | passed | 0.69 |
| `core.workspace_autosave_standalone` | passed | 0.76 |
| `core.workspace_document_bridge_standalone` | passed | 0.60 |
| `core.workspace_service_standalone` | passed | 1.06 |
| `test_classic_lock_rule` | passed | 17.57 |
| `test_track_manager_panel` | passed | 1.87 |
| `test_track_mixer` | passed | 7.64 |

## Planted faults

Each fault was switched on for one run of the tests that have to catch it, and was off again afterwards. "Rows" are the data rows of a
test function that failed; the first failing assertion is quoted.

| Fault | What is changed | For | What failed | First failing assertion |
|---|---|---|---|---|
| 3938a | the document does not tell its bridge that mute, solo and group are free | AC-1 | `groupOfALockedTrack` (1 row: song folder, stored after 500 ms) | Actual (QString::fromStdString(doc.comp().tracks[0].group)): ""; Expected (QString("Band")) : "Band" |
| 3938a | the same | AC-1 | `lockedTrack` (1 row: song folder, stored after 500 ms) | 'm->setMute(locked, true, &err)' was false (change alters locked material: track:TrackA (track 1 of 3)) |
| 3938a | the same | AC-1 | `listeningAidsOfALockedTrack` (1 row: song folder, stored after 500 ms) | 'doc.apply(name, op, &why)' was false (change alters locked material: track:Pad (track 2 of 3)) |
| 3938a | the same | AC-1 | `listeningAidsAfterReopening` | 'doc.apply("mute", [](Composition& s) { s.tracks[1].muted = true; return okStatus(); })' was false |
| 3938b | approvals and other writers get the same freedom as the person`s own edit | AC-2 | `lock_rule_check.cpp` | refused("approval", commitMute("main", ChangeKind::Approval, Actor::user(), ListeningAids::Allowed)) (line 220) |
| 3938b | the same | AC-2 | `approval` | '!doc->approve(changed, doc->revisionToken(), "approve", &why)' was false |

## Logs

The programs came from the local branch `wip/locks-all` (never pushed). The logs do not hold its commit; it was worked out on 23 December from the
branch's reflog and the times of the builds and logs. Every row of the tables above was compared with these logs and stands in them. They were
copied to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/` with a SHA256SUMS file.

| Log | What | Written | Commit of `wip/locks-all` |
|---|---|---|---|
| `normal.log` | the tests | 22 Dec 23:43 | `deab0bb371` |
| `plant-3938a.log` | planted fault 3938a | 22 Dec 23:21 | `7c8c13566d` |
| `plant-3938b.log` | planted fault 3938b | 22 Dec 23:21 | `7c8c13566d` |
