# Tasks: MG-3283 Loopback critique prints its facts and shows only located findings

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/s5a-findings.md

## Phase 1: Foundational

- [ ] T001 Declare FindingCheck, S5aFindingsCheck and checkS5aFindings() in include/midigenesis/orchestration/s5a_findings.h

## Phase 2: User Story 2 - only located, grounded findings (P1)

- [ ] T002 [US2] Implement the location, fact and uncertainty rules and the fixed reasons in src/orchestration/s5a_findings.cpp
- [ ] T003 [P] [US2] Test the five planted findings (1 accepted, 4 rejected with exact reasons), several failing rules, a non-object finding, no or empty findings in tests/unit/test_s5a_findings.cpp

## Phase 3: User Story 1 - facts text and the result (P1)

- [ ] T004 [US1] Add facts_text to every s5a result after the facts step and accepted_findings / rejected_findings for a JSON reply, with the output schema, in src/cli/studio/studio_critique_s5a.cpp
- [ ] T005 [US1] Assert facts_text equals the facts command's text, the frozen-prompt reply is rejected with "no bar or note" and "no uncertainty", a located reply is accepted and a planted F99 reply is rejected, in tests/cli/studio/critique/critique_s5a_check.cpp

## Phase 4: Polish

- [ ] T006 Reconfigure, build, run `^(test_s5a_findings|core\.studio_critique_s5a|core\.s5a_reference|cli\.studio_critique_s5a_loopback|cli\.studio_critique_facts|core\.studio_critique_facts|governance\.interface_index)$`
- [ ] T007 Regenerate tests/resources/generated/reference/interfaces/interface-index.json if it changed (MODE=check 0 defects)

## Dependencies

T001, T002 before T004; tests after their code. MVP: US2.
