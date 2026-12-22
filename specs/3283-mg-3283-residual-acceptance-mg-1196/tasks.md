# Tasks: MG-3283 Loopback critique prints its facts and shows only located findings

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/s5a-findings.md

## Phase 1: Foundational

- [X] T001 Declare FindingCheck, S5aFindingsCheck and checkS5aFindings() in include/midigenesis/orchestration/s5a_findings.h

## Phase 2: User Story 2 - only located, grounded findings (P1)

- [X] T002 [US2] Implement the location, fact and uncertainty rules and the fixed reasons in src/orchestration/s5a_findings.cpp
- [X] T003 [P] [US2] Test the five planted findings (1 accepted, 4 rejected with exact reasons), several failing rules, a non-object finding, no or empty findings in tests/unit/test_s5a_findings.cpp

## Phase 3: User Story 1 - facts text and the result (P1)

- [X] T004 [US1] Add facts_text to every s5a result after the facts step and accepted_findings / rejected_findings for a JSON reply, with the output schema, in src/cli/studio/studio_critique_s5a.cpp
- [X] T005 [US1] Assert facts_text equals the facts command's text, the frozen-prompt reply is rejected with "no bar or note" and "no uncertainty", a located reply is accepted and a planted F99 reply is rejected, in tests/cli/studio/critique/critique_s5a_check.cpp
- [ ] T008 [US1] Assert the warning appears when a finding is rejected and that a reply object without a `findings` array gives accepted_findings 0, an empty rejected_findings list and no such warning (clarification 2026-12-21), in tests/cli/studio/critique/critique_s5a_check.cpp

## Phase 4: Polish

- [X] T006 Reconfigure, build, run `^(test_s5a_findings|core\.studio_critique_s5a|core\.s5a_reference|cli\.studio_critique_s5a_loopback|cli\.studio_critique_facts|core\.studio_critique_facts|governance\.interface_index)$`
- [X] T007 Regenerate tests/resources/generated/reference/interfaces/interface-index.json if it changed (MODE=check 0 defects)
- [ ] T009 Rebuild and rerun `^(test_s5a_findings|core\.studio_critique_s5a)$` after T008

## Dependencies

T001, T002 before T004; tests after their code; T008 before T009. MVP: US2.

T001-T007 were checked against the code in the 2026-12-21 re-run (s5a_findings.cpp: confidence 0..1 inclusive at line 58,
reasons in the order location, fact, uncertainty; studio_critique_s5a.cpp lines 243-249: accepted/rejected for any parsed
reply, warning only when a finding is rejected).
