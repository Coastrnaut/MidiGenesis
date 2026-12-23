# MG-3934: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3934-results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/gui/document.cpp:386` (bool StudioDocument::apply) asks the rule before the edit can wait | `tests/gui/test_refused_edit_told.cpp:180` (lockedChordAndValidNote): refused in the harmony lane, Chorus named, the chord unchanged; `tests/gui/test_roll_region_lock.cpp:268` (rollEditsHonourRegionLocksDelayed): nothing waits after a refused roll edit and no version follows | met |
| FR-002 | the refused edit never enters the waiting list | `lockedChordAndValidNote`: a note edit before and one after are two versions, and the folder read by another connection equals the song shown | met |
| FR-003 | `src/workspace/autosave.cpp:126` (std::string takenBackText), `src/gui/document.cpp:195` (void StudioDocument::tellTakenBack) | `tests/gui/test_refused_edit_told.cpp:329` (anotherWriterTakesEditsBack): one notice with both names, oldest first, and "changed elsewhere"; `tests/gui/test_refused_edit_told.cpp:381` (readOnlyFolderSaysSo); other words and the 300 characters with the number left out: `tests/core_standalone/workspace_autosave_check.cpp:518` (int checkTakenBack) | met |
| FR-004 | every path ends in `flushPending`, `settleStore` or `retrySave`, and each of them tells | `anotherWriterTakesEditsBack`, rows delay, undo, redo, action and retry: the other writer's song is shown and no version is added, so nothing was undone | met |
| FR-005 | `src/gui/document.cpp:579` (void StudioDocument::stepHistory) | `tests/gui/test_refused_edit_told.cpp:404` (undoRefusedByTheFolder): "Nothing was undone", "Nothing was redone", each once | met |
| FR-006 | a refusal clears the waiting list, a fault keeps it, in `src/workspace/autosave.cpp:143` (FlushResult EditAutosave::flush) | `tests/gui/test_refused_edit_told.cpp:429` (failedSaveKeepsEdits); the end of `anotherWriterTakesEditsBack`: the badge is not failed after a refusal, the earlier fault of row retry stays shown, and the next stored edit clears it | met |
| FR-007 | `src/workspace/autosave.cpp:231` (FlushResult EditAutosave::finishAsync) | `tests/core_standalone/workspace_autosave_check.cpp:573` (int checkEditBesideNoChange) and, through the window with the real writer thread, `tests/gui/test_refused_edit_told.cpp:482` (realEditBesideNoChange) | met |
| FR-008 | the window posts it as every other notice | `anotherWriterTakesEditsBack`: in the status bar and in the list of notices. Its spoken text is the one of all notices (`test_notifications`) | met |
| FR-009 | one rule for both forms (MG-3931) | end of `lockedChordAndValidNote`: the text of the classic song is equal | met |
| SC-001 | as FR-001, FR-002 | same tests | met |
| SC-002 | as FR-003 | `anotherWriterTakesEditsBack`, `readOnlyFolderSaysSo`, `checkTakenBack` | met |
| SC-003 | as FR-007 | `realEditBesideNoChange` | met |
| SC-004 | as FR-006 | `failedSaveKeepsEdits`, `anotherWriterTakesEditsBack` | met |
| SC-005 | none, it is about the tests | planted faults 3931a, 3934b, 3934c and 3934d in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3934-results.md | met |
| AC-1 | as FR-001, FR-002 | `lockedChordAndValidNote`, with the window closed and the folder read again | met |
| AC-2 | the roll's own check (MG-3928) and the rule | `rollEditsHonourRegionLocksDelayed`: three kinds of lock, eight edits, 500 ms | met |
| AC-3 | as FR-003, FR-004 | `anotherWriterTakesEditsBack`, `readOnlyFolderSaysSo` | met |
| AC-4 | as FR-007 | `realEditBesideNoChange` | met |
| AC-5 | as FR-006 | `failedSaveKeepsEdits` | met |
| AC-6 | as FR-009 | `lockedChordAndValidNote` | met |

Added while building, both in spec.md: closing the window while edits are refused (`tests/gui/test_refused_edit_told.cpp:461` (closingWhileEditsAreRefused), `tests/core_standalone/workspace_shutdown_check.cpp:169` (int checkFailures)), and a key change over locks in the window (`tests/gui/test_refused_edit_told.cpp:217` (changedKeyOverLocks)).
