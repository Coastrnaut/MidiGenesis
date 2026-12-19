# Tasks: Section evaluation details shown in full (MG-2034)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/section-present.md
**Tests**: requested by the ledger acceptance (four backlog.cap_0452 tests).

## Phase 1: Setup

- [x] T001 Register program section_present_check and the four backlog.cap_0452 tests (cases contrast, fit, contract, threshold) in tests/adherence.cmake

## Phase 2: User Story 1 - contrast source and contributions (P1)

- [x] T002 [US1] Case contrast in tests/core_standalone/section_present_check.cpp: declared three-section song and a 24-bar sectionless song give sources declared / fallback_8_bar_blocks and a pair mean equal to song.section_contrast; a too-short song gives none
- [x] T003 [US1] sectionContrastReport and its JSON in include/midigenesis/analysis/section_report.h and src/analysis/section_report.cpp

## Phase 3: User Story 2 - excluded and tied sections (P2)

- [x] T004 [US2] Case fit: one excluded section (fewer than 4 strong-beat melody notes) and two tied sections; minimum equals song.melody_fit_section_min
- [x] T005 [US2] sectionFitReport and its JSON in src/analysis/section_report.cpp

## Phase 4: User Story 3 - repeatability contracts (P3)

- [x] T006 [US3] Case contract: every listed kind has a contract; note-equal MIDI with different bytes is repeatable under canonical_notes; a changed note is not; a one-byte JSON change is not; an unlisted kind is refused
- [x] T007 [US3] artifactContracts and compareArtifacts in include/midigenesis/analysis/artifact_contract.h and src/analysis/artifact_contract.cpp

## Phase 5: User Story 4 - threshold text (P4)

- [x] T008 [US4] Case threshold: 0.0496 vs 0.05 prints 0.0496 below; 0.0731 prints 0.07 above; 0.05 prints at
- [x] T009 [US4] thresholdText in src/analysis/artifact_contract.cpp

## Phase 6: Polish

- [x] T010 Build mg_core_tests and run the quickstart regex

## Dependencies

T001 first; stories independent; T010 last.
