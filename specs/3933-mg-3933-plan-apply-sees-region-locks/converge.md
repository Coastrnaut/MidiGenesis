# MG-3933: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3933-results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/mgl/editor.cpp:406` (bool compositionHasLocks), asked by the plan editor, the fix preview and `src/orchestration/workbench.cpp:239` (compositionHasLocks), through which the studio commands go too. The `mgl` commands always compile over the song that they are given, so they need no question | `tests/unit/test_mgl_editor_support.cpp:222` (detectsLocks): a region lock and unreadable region locks count | met |
| FR-002 | `src/gui/mgl_editor.cpp:499` (bool MglEditorPanel::previewPlan), `applyPlan` | `tests/gui/test_mgl_editor.cpp:343` (regionLockStopsThePlan): lock, bars and reason named, Apply off, outline shown, `applyPlan` refused with the song and version the same; the second half applies with another seed than the preview | met |
| FR-003 | `src/orchestration/workbench.cpp:229` (LoadResult loadPlan) checks before the song is replaced | `tests/gui/test_composer_workbench.cpp:603` (loadPlanKeepsRegionLock): song and version the same after the refusal | met |
| FR-004 | `src/orchestration/workbench.cpp:426` (Preview preview), `approvedComposition` | `tests/unit/test_composer_workbench_core.cpp:215` (lockedBarsRefuseProposals): three kinds of proposal, two kinds of lock; a comparison made to look accepted is refused at approval | met |
| FR-005 | `src/orchestration/workbench.cpp:172` (std::string lockSnapshot) | `tests/unit/test_composer_workbench_core.cpp:174` (lockDigestTracksLockedBars): note and controller inside, note outside, another track, a changed reason, a removed lock, timing only and content only | met |
| FR-006 | the new part is written only when there is something in it | `tests/unit/test_composer_workbench_core.cpp:276` (songsWithoutBarLocksAreAsBefore): exactly the five former keys. The bytes themselves are held by the stored evidence fingerprints in the evidence kit tests | met |
| FR-007 | a song without locks gives the compiler no base | `songsWithoutBarLocksAreAsBefore` | met |
| FR-008 | `src/orchestration/workbench.cpp:277` (offlineProposals) drops what the comparison would refuse | `lockedBarsRefuseProposals`: each proposal offered can be compared | met |
| FR-009 | `src/orchestration/fix_preview.cpp:232` (compositionHasLocks) | the existing fix preview tests, unchanged | met, by the existing tests |
| FR-010 | `src/workspace/plan_bridge.cpp:27` (erase(kRegionLocksKey)), asked by every edit of a song folder through `sameMusic` | `tests/core_standalone/workspace_plan_bridge_check.cpp:120` (int checkLockedBarsKeepAttached): attached after locking and unlocking, proposals offered; detached after a note outside the bar and, with a lock on the timing only, inside it; with a full lock the inside note is refused and nothing changes | met |
| SC-001 | as FR-002, FR-003 | `regionLockStopsThePlan` and `loadPlanKeepsRegionLock`, each in both forms | met |
| SC-002 | same | the second plan in the same two tests | met |
| SC-003 | as FR-004 | `lockedBarsRefuseProposals`; in the window `tests/gui/test_composer_workbench.cpp:633` (comparisonNamesTheRegionLock) | met |
| SC-004 | as FR-006, FR-007 | same tests | met |
| SC-005 | none, it is about the tests | planted faults 3933a, 3933b and 3933c in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3933-results.md | met |
| AC-1 | as FR-002, FR-003 | the ledger's case, bars 5 to 8 of one track, in the plan editor; one locked bar in the workbench | met |
| AC-2 | as FR-004 | the three kinds in the shared code; in the window a chord proposal, Approve off, both forms | met. The velocity, transpose and phrase kinds run in the code that both forms share, not in the window |
| AC-3 | as FR-005 | `lockDigestTracksLockedBars` | met |
| AC-4 | as FR-007 | `songsWithoutBarLocksAreAsBefore` | met |
