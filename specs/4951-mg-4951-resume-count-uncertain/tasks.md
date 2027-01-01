# Tasks: the resume choice counts what will really continue (MG-4951)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/count-line.md, quickstart.md

A box is ticked only from a build or test log that is named beside it.

## Phase 1: User Story 1 - The number is true (P1)

**Independent test**: `countsWhatContinues` in tests/gui/test_resume_choice.cpp

- [ ] T001 [US1] Test `countsWhatContinues` in tests/gui/test_resume_choice.cpp: the four mixtures and all five states (AC 1 to 3, SC-001, SC-002). Plant `planted-mg4951-uncertain-counted.patch` turns it red
- [ ] T002 [US1] `resumeSendsNothingAgain` reads the line of the choice that opens from the saved session (AC 4, FR-005) in tests/gui/test_resume_choice.cpp
- [ ] T003 [US1] `resumeCountText` in src/gui/resume_choice.h and src/gui/resume_choice.cpp, shown by `ResumeChoiceDialog` (FR-001 to FR-004)

## Phase 2: Polish

- [ ] T004 The old line replaced in specs/3940-mg-3940-studio-resume-thumbnail/contracts/resume-choice.md
- [ ] T005 Quickstart steps 1 and 2 run
- [ ] T006 The owner's word on the sentence (contracts/count-line.md)

## Dependencies

T003 makes T001 and T002 pass. T005 last. One story; nothing to run beside it.
