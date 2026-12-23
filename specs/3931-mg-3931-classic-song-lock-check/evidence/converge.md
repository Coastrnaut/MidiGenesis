# MG-3931: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/gui/document.cpp:384` (bool StudioDocument::apply), `src/gui/document.cpp:430` (bool StudioDocument::setComposition): `locksAllow` on the song shown, before anything changes; a scoped undo ends in the same check | `tests/gui/test_classic_lock_rule.cpp:238` (everyWayAgainstEveryLock): eight ways against each lock they can reach, refused, nothing changed; `tests/gui/test_classic_lock_rule.cpp:318` (undoInPassage): the ninth | met |
| FR-002 | `src/workspace/lock_rule.cpp:116` (Status checkLockRule) is the only rule; `src/workspace/service.cpp:596` (checkLockRule) and `locksAllow` both call it | `tests/core_standalone/lock_rule_check.cpp:106` (int everyLock): the answer without a folder equals the folder's, text included, for each kind of lock; a new lock with an edit of free music is allowed; `tests/core_standalone/lock_rule_check.cpp:147` (int heard) for bars heard as before | met |
| FR-003 | codes and names in `src/workspace/lock_rule.cpp:116` (Status checkLockRule) | `tests/gui/test_classic_lock_rule.cpp:196` (Refusal refusedIn): song, version, undo, redo, unsaved mark and saved file are the same after the refusal; the name and the region's reason are compared in `tests/gui/test_classic_lock_rule.cpp:238` (everyWayAgainstEveryLock); two locks both named: `tests/core_standalone/lock_rule_check.cpp:138` (int severalLocks); the second code: `tests/gui/test_classic_lock_rule.cpp:378` (lockStepsAlone) | met |
| FR-004 | `src/gui/document.cpp:542` (checkPersonApproval) | `tests/gui/test_classic_lock_rule.cpp:345` (void approval): a changed locked track, a cleared lock and a new lock are each refused with `ws.service.locked`, in both forms; a change elsewhere is taken | met |
| FR-005 | `src/gui/document.cpp:577` (void StudioDocument::stepHistory) asks nothing | `tests/gui/test_classic_lock_rule.cpp:318` (undoInPassage): two Undo and two Redo pass over a lock and the edit under it | met |
| FR-006 | `src/gui/document.cpp:441` (Status StudioDocument::loadSong), `load`, `recover` | `tests/gui/test_classic_lock_rule.cpp:522` (loadingOverALockedSong): import, new, open of a file and recovery replace a song in which everything is locked | met |
| FR-007 | `src/gui/document.cpp:437` (void StudioDocument::loadForComparisonWithoutLockCheck); the key has the comparison panel as its only friend | `tests/gui/test_classic_lock_rule.cpp:562` (comparingSongsWithDifferentLocks): either side becomes the longer one when it is given the longer song, over locked copies; `tests/gui/test_classic_lock_rule.cpp:582` (onlyTheComparisonLoadsWithoutTheCheck) scans src/ | met |
| FR-008 | the rule stands before the question in `src/gui/document.cpp:384` (bool StudioDocument::apply) | `tests/gui/test_tempo_key_lock_warning.cpp:203` (refusedWithoutAQuestion): section and region, named, asked 0 times, both forms; the question stays: `tests/gui/test_tempo_key_lock_warning.cpp:106` (tempoOverATrack) | met |
| FR-009 | `ListeningAids::Allowed` for a classic song in `src/gui/document.cpp:411` (bool StudioDocument::locksAllow) | `tests/gui/test_classic_lock_rule.cpp:407` (listeningAidsOfALockedTrack); the seven other properties, alone and with a mute: `tests/gui/test_classic_lock_rule.cpp:489` (restOfALockedTrack) | met |
| FR-010 | `service.cpp` calls the moved rule with the step kinds it had; going back is not asked about hearing | `tests/core_standalone/lock_rule_check.cpp:106` (int everyLock) for results and texts. Replay: the existing workspace tests, unchanged, which build histories with locks and open them again (`core.r7_lock_cases`, `core.workspace_*`) | met, by the existing tests |
| FR-011 | without a lock `src/workspace/lock_rule.cpp:119` (delta.before.empty()) returns before any other question | `tests/gui/test_classic_lock_rule.cpp:273` (withoutLocksNothingChanges): song and saved file equal those of the edit made on a plain copy | met |
| SC-001 | as FR-001 | the table and the passage test above. A passage undo has no folder half (FR-002) | met |
| SC-002 | as FR-005 to FR-007 | `lockStepsAlone`, `undoInPassage`, `loadingOverALockedSong`, `comparingSongsWithDifferentLocks` | met |
| SC-003 | none, it is about the tests | planted faults 3931a to 3931d in results.md | met when results.md shows all four |
| SC-004 | as FR-011 | `withoutLocksNothingChanges` | met |
| AC-1 | as FR-001 | the ledger names an autosave delay of 0 and one test over every path: `everyWayAgainstEveryLock` runs the folder without a delay | met |
| AC-2 | as FR-004 | `tests/gui/test_composer_session.cpp:291` (refusedPlanStaysWaiting): a session from a brief, the Lead locked while its plan waits, approval refused naming LEAD, song the same. Since MG-3947 such a session does not start over a lock that is set earlier: `tests/gui/test_composer_session.cpp:470` (lockedSongRefusesTheStart) | met |
| AC-3 | as FR-005 | `undoInPassage`, region row | met |
| AC-4 | as FR-002 | `lockStepsAlone`: five kinds, both forms | met |
| AC-5 | as FR-006, FR-007 | `loadingOverALockedSong`, `comparingSongsWithDifferentLocks`. New and Compose both go through `loadSong`; the commands themselves are tested with a locked classic song in MG-3935 | met |
| AC-6 | as FR-008 | `refusedWithoutAQuestion`, `tempoOverATrack` | met |
| AC-7 | as FR-011 | `withoutLocksNothingChanges`, with undo in a passage | met |
