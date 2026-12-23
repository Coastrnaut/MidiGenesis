# MG-3947: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3947-results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/gui/composer_session.cpp:67` (StartingScore compilePlan), called for a brief, a plan and a resumed run; `src/orchestration/session_locks.cpp:36` (SongCompile compileOverSong) | `tests/unit/test_session_locks.cpp:117` (compilesOverTheSong): each of the five kinds is in the starting score and its music is whole; `tests/gui/test_composer_session.cpp:438` (sessionKeepsTheLocksOfTheSong); resumed: `tests/gui/test_composer_resume_run.cpp:197` (interruptedRunResumesAtTheNextTurn), row "locked track" | met |
| FR-002 | the refusal comes before `mayReplaceRestored` and `start` | `tests/gui/test_composer_session.cpp:475` (lockedSongRefusesTheStart): 0 requests, 0 questions | met |
| FR-003 | `src/gui/composer_session.cpp:62` (Nothing was sent. Unlock it) | `lockedSongRefusesTheStart`: name of the lock and both ways on; five reasons in `tests/unit/test_session_locks.cpp:156` (namesTheLockInTheWay) | met |
| FR-004 | as FR-002 | `lockedSongRefusesTheStart`: song, listed rows, run number and stored record the same. A run is resumable only while the song is the version it began with, so a lock set later makes it "the song changed": row "lock set after the interruption" of `interruptedRunResumesAtTheNextTurn`, nothing sent, the run still recorded | met |
| FR-005 | `src/orchestration/session_locks.cpp:62` (std::string lockNote), `src/orchestration/coordinator.cpp:969` (lockNote(snap) | `tests/unit/test_session_locks.cpp:78` (namesWhatIsLocked): order, bars, no reason of the person; `tests/unit/test_session_locks.cpp:99` (cutsALongList): length and "more"; `tests/unit/test_orch_coordination.cpp:259` (rolesAreToldWhatIsLocked): every request | met |
| FR-006 | the text is added in front of the layer that withholds names | `rolesAreToldWhatIsLocked`, second half: LEAD is not in the request when names are withheld | met |
| FR-007 | without a lock no wrapper is made, and the plan is compiled as before | `tests/unit/test_orch_coordination.cpp:273` (songWithoutLocksSendsTheSameBytes) compares the instructions of all requests; the other parts of a request are not touched by `LockNotedProvider::send` (read) | met |
| FR-008 | `src/orchestration/session_locks.cpp:105` (bool onlyLocksDiffer), `withLocksOf` | `tests/gui/test_composer_session.cpp:531` (lockSetDuringTheSession): the change in the way is refused and waits, another is taken, the lock stays; `tests/unit/test_session_locks.cpp:214` (seesOtherDifferencesThanLocks) | met |
| FR-009 | `onlyLocksDiffer` is false when anything but locks differs | `lockSetDuringTheSession`: a changed note gives `ws.service.stale`, a cleared lock does not (MG-4044); `seesOtherDifferencesThanLocks`: each kind of lock with an edited note, one note less, another title | met |
| FR-010 | same code for both forms | the three window tests run both forms | met |
| SC-001 | as FR-001 | `sessionKeepsTheLocksOfTheSong`: 6 cases | met |
| SC-002 | as FR-002 | `lockedSongRefusesTheStart`: 3 cases, both forms | met |
| SC-003 | as FR-007 | `songWithoutLocksSendsTheSameBytes` | met |
| SC-004 | as FR-008 | `lockSetDuringTheSession` | met |
| SC-005 | none, it is about the tests | planted fault 3947a in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3947-results.md | met |
| AC-1 | as FR-001, FR-005 | `sessionKeepsTheLocksOfTheSong`; every request at the fake provider was told of the locks | met |
| AC-2 | as FR-002, FR-003 | `lockedSongRefusesTheStart` | met |
| AC-3 | as FR-008 | `lockSetDuringTheSession` | met |
| AC-4 | as FR-007 | `songWithoutLocksSendsTheSameBytes` | met |
