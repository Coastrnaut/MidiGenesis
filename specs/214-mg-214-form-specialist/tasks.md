# Tasks: MG-214 Form specialist

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/form-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/orchestration/form_specialist.h per contracts/form-api.md: `FormDevice` (return, contrast, development, climax), `formDeviceName`, `formDeviceFromName`, `FormConstraintKind`, `FormConstraint` (status "met | violated | unknown", origin "scheme | request"), `formConstraintsFromScheme`, `formSectionSimilarity`, `FormSection` (role "theme | return | development | contrast | empty | unknown"), `FormFinding` (codes form.no_return, form.no_contrast, form.no_climax, form.early_climax, form.constraint, form.constraint_unknown), `FormOptions`, `FormReview`, `FormRequest` (candidates "1..8"), `FormCandidate`, `FormResult`, `analyseForm`, `formReviewToJson`, `proposeForm`, `formProposal` (FR-001..FR-009)

## Phase 2: User Story 1 - Form analysis and form-aware checks (P1)

- [X] T002 [US1] Write failing tests in tests/unit/test_orch_form.cpp: `roleProfile`, `deviceNames`, `rolesAndScheme` (hand-built A / new B / exact copy A2 -> theme, contrast, return, scheme `A B A`, similarity recomputed by an independent oracle), `developmentRole` (transposed copy with changed notes -> development, letter `A'`), `emptyAndUnknown` (a section without pitched notes -> empty; drums ignored), `formChecks` (no_return on three contrasting sections, no_contrast on all returns, no_climax on equal energies, early_climax when the first section is highest), `noSections` (orch.form.no_sections) (FR-001, FR-002, SC-001)

## Phase 3: User Story 2 - Recurrence constraints (P1)

- [X] T003 [US2] Write failing tests in tests/unit/test_orch_form.cpp: `schemeParsing` (`A B A' C A` and `ABA'CA` -> the same constraints; mismatch and malformed schemes -> error, no constraints), `schemeConstraints` (`form` intent constraint `A B A` on a score whose third section is new -> violated return at its first bar; on an exact return -> met), `requestConstraints` (contrast and climax constraints from options; unknown section -> unknown, never met) (FR-003, SC-001)

## Phase 4: User Story 3 - Plan return, contrast, development, climax (P1)

- [X] T004 [US3] Write failing tests in tests/unit/test_orch_form.cpp on the MGL fixture: `returnExact` (return A2 <- A for LEAD: applying the plan via MG-202 approval gives an exact restatement; independent recount: only LEAD notes in A and A2 changed), `contrastCandidates` (B vs A for LEAD: similarity <= 0.3, planned engine restored, nothing outside LEAD in B changed), `developmentCandidates` (af_* strategies; a bar recurs inside the section), `climaxCandidate` (target C becomes the single maximum), `deterministicDistinct`, `badRequests` (unknown device/section/reference/track, same target and reference, track not playing, override engine, polyphonic return reference, 0 and 9 candidates, non-form strategy for development) (FR-004..FR-006, SC-002, SC-003)

## Phase 5: User Story 4 - Locks and proposals (P2)

- [X] T005 [US4] Write failing tests `lockedNotesSurvive` (a locked LEAD note in another section survives contrast dry runs and approval), `lockedRefused` (track and target section -> orch.form.locked), `proposalThroughState` (author form_specialist; transaction and plan revision kinds; nothing before approval; approved result equals the dry run) in tests/unit/test_orch_form.cpp (FR-007, FR-008, SC-004)

## Phase 6: User Story 5 - Commentary (P3)

- [X] T006 [US5] Write failing test `providerCommentary` (mock labelled; bad answer falls back; offline JSON stable) in tests/unit/test_orch_form.cpp (FR-009)
- [X] T007 Add a form step to tests/core_standalone/orchestration_check.cpp (device names; review of a three-section plan; a contrast candidate stages)
- [X] T008 Record the failing build to .autonomy/evidence/MG-214/red-phase-build.log
- [X] T009 Implement src/orchestration/form_specialist.cpp per spec Clarifications (similarity, roles, scheme, climax, checks, constraints, return plan revision, contrast/development transactions, climax plan revision, allowed-region check, confirmation, ranking, metrics, commentary) and add the `form_specialist` profile to src/orchestration/role.cpp

## Phase 7: Polish

- [X] T010 [P] Write docs/orchestration/form-specialist.md (measure, roles, checks, constraints, devices, sources S017/S028/S062) and add the MG-214 note to docs/research/round2-musical-intelligence.md
- [X] T011 Run the native checks (Debug and Release builds, Release ctest orch subset, core-only build and tests, research check) and save .autonomy/evidence/MG-214/feature-check.log (SC-004)
- [X] T012 Commit `feat(mg-214): ...` without attribution trailers

## Dependencies

T001 -> T002..T007 -> T008 red build -> T009 -> T010..T012.

## Parallel opportunities

T010 alongside T011 preparation.

## Implementation strategy

MVP = US1 + US2 (form analysis and recurrence constraints); then the devices, locks/proposals and commentary.
