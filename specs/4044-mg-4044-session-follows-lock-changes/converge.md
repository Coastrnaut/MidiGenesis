# MG-4044: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4044-results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/orchestration/coordinator.cpp:839` (SnapshotPtr Coordinator::followLocks), called before each role, before the parallel roles, before the review and before the reviewer role; `src/orchestration/state.cpp:716` (CommitResult CompositionState::takeLocks) | `tests/unit/test_orch_coordination.cpp:298` (followsTheLocksOfTheOpenSong): five kinds, set and removed, and there from the start and removed: the request after the change and the copy; `tests/unit/test_orch_coordination.cpp:370` (parallelRolesGetTheLocksTogether) | met |
| FR-002 | `takeLocks` changes the locks of the score only; the open song is a const copy | `tests/unit/test_orch_state.cpp:439` (takesOverTheLocksOfASong): whole score, older version untouched; `tests/gui/test_composer_session.cpp:633` (locksDuringTheRunReachTheNextRole): the open song is the same after the run | met |
| FR-003 | the request is made from the version that `followLocks` returns | `followsTheLocksOfTheOpenSong`: each request is that of a session without locks plus `lockNote` of the open song, or nothing | met |
| FR-004 | `src/orchestration/coordinator.cpp:857` (locked from here on: ) | `followsTheLocksOfTheOpenSong`: exactly the two entries, no "private words"; `tests/unit/test_orch_coordination.cpp:346` (sameLocksChangeNothing): one entry with a lock at the start, none without | met |
| FR-005 | the loop over `queued_` in `followLocks`; the lock rule in the merge and at staging | `tests/unit/test_orch_coordination.cpp:391` (lockDuringTheWorkRefusesItsChange): each change of a session refused by a lock that came while its role worked, the lock named; the other change staged on the new version and approved | met |
| FR-006 | `src/gui/composer_session.cpp:650` (orch::onlyLocksDiffer(docBaseScore_) | `tests/gui/test_composer_session.cpp:531` (lockSetDuringTheSession): approved after the unlock, `ws.service.stale` after an edit; `tests/unit/test_session_locks.cpp:214` (seesOtherDifferencesThanLocks) | met |
| FR-007 | `src/orchestration/session_locks.cpp:75` (Composition withLocksOf) is exact | `lockSetDuringTheSession`: the lock stays after an approval, and is not brought back after the unlock; `tests/unit/test_session_locks.cpp:177` (takesOverLocks) | met |
| FR-008 | nothing is taken over and nothing logged when the locks are the same | `sameLocksChangeNothing`: all requests, the log and the number of versions equal to a session that does not look | met |
| FR-009 | the studio gives the song it shows, stored or not | `locksDuringTheRunReachTheNextRole`: classic, and a folder with a delay of 500 ms in which the lock is still pending | met |
| FR-010 | `followLocks` asks no provider and counts no step | `followsTheLocksOfTheOpenSong`: steps and calls equal to the session without a change | met |
| SC-001 | as FR-001 | `followsTheLocksOfTheOpenSong`: 5 kinds, both ways | met |
| SC-002 | as FR-005 | `lockDuringTheWorkRefusesItsChange`: no pending change breaks the lock | met |
| SC-003 | as FR-006 | `lockSetDuringTheSession`: after the unlock no waiting change is in the way of the song; one is approved, no lock afterwards | met |
| SC-004 | none, it is about the tests | planted fault 4044a in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4044-results.md | met |
| AC-1 | as FR-001, FR-004 | `followsTheLocksOfTheOpenSong`, `locksDuringTheRunReachTheNextRole`, `tests/gui/test_composer_session.cpp:677` (lockBeforeThePlanIsApproved) | met |
| AC-2 | as FR-005 | `lockDuringTheWorkRefusesItsChange` | met |
