# MG-3932: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3932-results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/gui/composer_session.cpp:627` (bool ComposerSessionService::approveRow): `checkApproval`, then the song, then `approve` | `tests/gui/test_composer_session.cpp:329` (refusedChangeStaysWaiting): the session is still at its first version after two refusals | met |
| FR-002 | the row is written only after the song took it | `refusedChangeStaysWaiting`: the waiting rows and the refused content are the same object as before; the stored record of a folder says `staged`; `tests/gui/test_composer_session.cpp:398` (failedSaveCanBeTriedAgain) for a refusal that is not a lock | met |
| FR-003 | as FR-001 | `refusedChangeStaysWaiting`: the other prepared change is the same as before; `failedSaveCanBeTriedAgain`: the next accepted change equals what was prepared | met |
| FR-004 | `src/orchestration/state.cpp:663` (StateError CompositionState::checkApproval) | `tests/unit/test_orch_state.cpp:347` (checkingAnApproval): five refusals, same code and words as `approve`, nothing changed; `tests/gui/test_composer_session.cpp:179` (staleApprovalAndUndo): song, version and undo untouched by an approval that the session refuses | met |
| FR-005 | the status takes the document's reason | `refusedChangeStaysWaiting`: LEAD is in the text; `failedSaveCanBeTriedAgain`: the storage reason is | met |
| FR-006 | as FR-001 | `failedSaveCanBeTriedAgain`, first round: the same row is approved, one version more | met |
| FR-007 | the order after acceptance is unchanged | `tests/gui/test_composer_session.cpp:237` (offlineJourneyFromPlan) (classic), `failedSaveCanBeTriedAgain` after the fault is gone (folder), and the older session tests | met |
| FR-008 | a refusal returns before the coordinator goes on | `refusedPlanStaysWaiting`: status still waits for approval, no analysis role in the log after two refusals; the provider half is `tests/gui/test_composer_session.cpp:438` (sessionKeepsTheLocksOfTheSong), where every counted request belongs to the run itself | met |
| SC-001 | as FR-002, FR-006 | rows kept and rejectable: every row is rejected at the end of `refusedChangeStaysWaiting`; approvable again: `failedSaveCanBeTriedAgain` | met |
| SC-002 | as FR-003 | `failedSaveCanBeTriedAgain`, both rounds, whole songs | met |
| SC-003 | none, it is about the tests | planted fault 3932 in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3932-results.md | met |
| SC-004 | none | `offlineJourneyFromPlan`, `briefJourney`, `rejectAndCancel` and the consent tests are unchanged; `staleApprovalAndUndo` only gained assertions | met |
| AC-1 | as FR-001 | `refusedChangeStaysWaiting` in both forms (record, song, undo, version), `refusedPlanStaysWaiting` for the plan | met |
| AC-2 | as FR-003 | `refusedChangeStaysWaiting`, `failedSaveCanBeTriedAgain` | met |
| AC-3 | `src/gui/composer_session.cpp:650` (orch::onlyLocksDiffer(docBaseScore_) | as amendment 003 says it: `refusedChangeStaysWaiting`: rows kept after the unlock, `ws.service.locked` with LEAD named when it is locked again, `ws.service.stale` and "review again" after an edit, each rejected; `tests/gui/test_composer_session.cpp:531` (lockSetDuringTheSession): approved after the unlock | met in the wording of amendment 003 |
| AC-4 | as FR-006 | `failedSaveCanBeTriedAgain` | met |
| AC-5 | as FR-004, FR-007 | `checkingAnApproval`, `staleApprovalAndUndo`, `offlineJourneyFromPlan` | met |
