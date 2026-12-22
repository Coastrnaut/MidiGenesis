# Tasks: Mark unsupported change summary (MG-2516)

**Input**: spec.md, plan.md, data-model.md, contracts/summary-check.md
**Tests**: requested (test `backlog.r8_243.ac01`).

## Phase 1: Setup

- [ ] T001 Record in specs/2516-mg-2516-extends-mg-455-proposal-detail/research.md the lines of src/orchestration/proposal_detail.cpp where notes are mapped and NoteChanges built, and confirm the MG-455 check fixture's finding is supported

## Phase 2: Foundational

- [ ] T002 Add `SummaryCheck {finding, supported, reason}` and `summaryChecks`, `summarySupported = true`, `unsupportedFindings = 0` to `ProposalDetail` in include/midigenesis/orchestration/proposal_detail.h

## Phase 3: User Story 1 - mark unsupported findings (P1)

- [ ] T003 [US1] In src/orchestration/proposal_detail.cpp collect the touched (track, bar) set while building changes (added: candidate version; removed: base version; modified: both), every bar from the start bar to the bar of "start + length - 1"
- [ ] T004 [US1] After the walk, check each rationale finding (track named: exact (track, bar); else any track in the bar) with reasons "no note changed in bar N" / "no note changed on track T in bar N"; whole summary unsupported when a summary or findings exist and no note changed

## Phase 4: User Story 2 - unchanged text when supported (P1)

- [ ] T005 [US2] In `ProposalDetail::text()` add, only for unsupported items, the note under the finding line, the count line and the whole-summary line, worded as in contracts/summary-check.md

## Phase 5: Tests and polish

- [ ] T006 Write tests/core_standalone/summary_support_check.cpp: Bass note added in bar 1 with findings bar 1 (Bass), bar 1 (Drums), bar 4; a candidate without a summary and the MG-455-style fully supported text compared with the text built without marks; no events added; a long note spanning bars; planted track-blind check caught
- [ ] T007 Register `backlog.r8_243.ac01` in tests/core/CMakeLists.txt, dropped row in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T008 Build mg_core_tests; run `^backlog\.r8_243\.ac01$|^core\.proposal_detail$|^governance\.(r6_test_honesty|gate_core_step_dropped_list)$` and the variant jobs and agentviz badge checks

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008.
