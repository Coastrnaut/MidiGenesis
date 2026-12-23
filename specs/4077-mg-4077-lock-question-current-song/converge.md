# MG-4077: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4077-results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/gui/document.cpp:394` (const Composition askedAbout): the songs are compared by content after the answer | `tests/gui/test_tempo_key_lock_warning.cpp:135` (songChangesBehindTheQuestion) | met |
| FR-002 | `src/gui/document.cpp:401` (doc.lock_warning.song_changed) | `songChangesBehindTheQuestion`: song, undo, unsaved mark and version of the newer song unchanged, both forms; in the window, with another program: `tests/gui/test_refused_edit_told.cpp:293` (anotherWriterBehindTheQuestion) | met |
| FR-003 | by content, not by version | `tests/gui/test_tempo_key_lock_warning.cpp:175` (sameSongBehindTheQuestion): a waiting edit is stored while the question is open, and the change is made | met |
| FR-004 | the rule before the question (MG-3931), waiting edits (MG-3934) | `tests/gui/test_refused_edit_told.cpp:217` (changedKeyOverLocks): refused, cancelled and made; the folder is read again each time | met |
| FR-005 | `src/orchestration/lock_check.cpp:588` (w.malformed = rangeTiming) | `tests/core_standalone/tempo_key_lock_warning_check.cpp:70` (int tempos): tempo, metre and a late key are named; a note and a title are not | met |
| FR-006 | `src/gui/mainwindow.cpp:419` (setLockWarningConfirm) | `changedKeyOverLocks`: the box of the window appears once over a song folder | met |
| SC-001 | as FR-001, FR-002 | `songChangesBehindTheQuestion`, `anotherWriterBehindTheQuestion` | met |
| SC-002 | as FR-004 | `changedKeyOverLocks` | met |
| SC-003 | as FR-005 | `tempos`; readable locks: `tests/gui/test_tempo_key_lock_warning.cpp:237` (noPromptWhenUnaffected) | met |
| SC-004 | none, it is about the tests | planted faults 4077a, 3931a, 4077c and 3934d in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4077-results.md | met |
| AC-1 | as FR-001, FR-002 | same tests; the clause "or refused with the reason" was chosen | met |
| AC-2 | as FR-004 | `changedKeyOverLocks` | met |
| AC-3 | as FR-005 | `tempos` | met |
| AC-4 | as FR-006 | `changedKeyOverLocks` | met |
