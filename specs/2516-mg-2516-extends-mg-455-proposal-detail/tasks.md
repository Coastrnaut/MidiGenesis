# Tasks: Mark unsupported change summary (MG-2516)

**Input**: spec.md, plan.md, data-model.md, contracts/summary-check.md
**Tests**: requested (test `backlog.r8_243.ac01`).

## Phase 1: Setup

- [X] T001 Record in specs/2516-mg-2516-extends-mg-455-proposal-detail/research.md the lines of src/orchestration/proposal_detail.cpp where notes are mapped and NoteChanges built, and confirm the MG-455 check fixture's finding is supported

## Phase 2: Foundational

- [X] T002 Add `SummaryCheck {finding, supported, reason}` and `summaryChecks`, `summarySupported = true`, `unsupportedFindings = 0` to `ProposalDetail` in include/midigenesis/orchestration/proposal_detail.h

## Phase 3: User Story 1 - mark unsupported findings (P1)

- [X] T003 [US1] In src/orchestration/proposal_detail.cpp collect the touched (track, bar) set while building changes (added: candidate version; removed: base version; modified: both), every bar from the start bar to the bar of "start + length - 1"
- [X] T004 [US1] After the walk, check each rationale finding (track named: exact (track, bar); else any track in the bar) with reasons "no note changed in bar N" / "no note changed on track T in bar N"; whole summary unsupported when a summary or findings exist and no note changed

## Phase 4: User Story 2 - unchanged text when supported (P1)

- [X] T005 [US2] In `ProposalDetail::text()` add, only for unsupported items, the note under the finding line, the count line and the whole-summary line, worded as in contracts/summary-check.md

## Phase 5: Tests and polish

- [X] T006 Write tests/core_standalone/summary_support_check.cpp: Bass note added in bar 1 with findings bar 1 (Bass), bar 1 (Drums), bar 4; a candidate without a summary and the MG-455-style fully supported text compared with the text built without marks; no events added; a long note spanning bars; planted track-blind check caught
- [X] T007 Register `backlog.r8_243.ac01` in tests/core/CMakeLists.txt, dropped row in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T008 Build mg_core_tests; run `^backlog\.r8_243\.ac01$|^core\.proposal_detail$|^governance\.(r6_test_honesty|gate_core_step_dropped_list)$` and the variant jobs and agentviz badge checks

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008.

## Phase 6: Convergence

- [X] T009 In tests/core_standalone/summary_support_check.cpp check that a result that changes no note cannot be stored (storeIngestedCandidate refuses it with ws.service.noop and writes no event), and keep the detail built without changes as the check that the whole summary is marked and every finding is unsupported per US1/AC4, FR-004 (partial)
- [X] T010 In tests/core_standalone/summary_support_check.cpp check byte identity: the fully supported text equals the marked text with exactly its mark lines removed, and the no-summary text equals the same detail built without checks per SC-002, US2/AC1-2, FR-005 (partial)
- [X] T011 Add the spec's fixture to tests/core_standalone/summary_support_check.cpp: one Bass note added in bar 1, findings bar 1 (Bass), bar 1 (Drums) and bar 4; 1 of 3 supported, reasons "no note changed on track Drums in bar 1" and "no note changed in bar 4" per SC-001, T006 (partial)
