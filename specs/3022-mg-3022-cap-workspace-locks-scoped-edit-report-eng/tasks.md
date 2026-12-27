# Tasks: Report of a scoped edit (MG-3022)

**Input**: specs/3022-mg-3022-cap-workspace-locks-scoped-edit-report-eng/ (spec, plan, research, data-model, contracts/scoped-edit-report.md, quickstart)

**Tests**: required (SC-001..SC-003). Feature test regex: `^backlog\.mg_3022\.` (also rerun `^core\.regen_scope`)

**Splits**: MG-3022-gui (develop-idea panel shows the report); no task here touches src/gui.

## Phase 1: Setup

- [X] T001 (the code written from it builds, g7-build7.log) Read src/workspace/scoped_accept.cpp, include/midigenesis/workspace/scoped_accept.h, include/midigenesis/workspace/scope_check.h and tests/regen_scope.cmake (how regen_scope_core_check is registered)

## Phase 2: Foundational

- [X] T002 (built, g7-build7.log; text() checked in ac01_intended_and_actual, g7-final-2.log) In include/midigenesis/workspace/scoped_accept.h declare `ScopedEditReport` per contracts/scoped-edit-report.md and data-model.md (all id lists "sorted note ids", `priorKept` "absent (unknown) when a read failed; absent on success"), `acceptScopedProposalReported`, `acceptFromSetReported`, `scopedEditReportJson` (schema "mg.ws.scoped_edit_report/1"); a `text()` member that names each list with `describeNoteIds` (at most 20 ids, then "(+N more)"); keep both existing declarations unchanged

## Phase 3: User Story 1 - intended and actual changed notes (P1)

**Independent test**: `backlog.mg_3022.ac01_intended_and_actual`.

- [X] T003 [US1] (backlog.mg_3022.ac01_intended_and_actual passed, g7-final-2.log) In src/workspace/scoped_accept.cpp implement the intended lists: `changed = changedNoteIds(proposal.base, proposal.result)`, `outside = outOfScopeNoteIds(proposal.base, proposal.result, scope)`, intended = changed minus outside, split into added (only in result), removed (only in base), altered (in both); all ascending
- [X] T004 [US1] (backlog.mg_3022.ac01_intended_and_actual passed, g7-final-2.log) Implement `acceptScopedProposalReported`: read `service.snapshot(branch)` (before), call the unchanged `acceptScopedProposal`, read the head again (after); on success actual = `changedNoteIds(before.envelope.score, after.envelope.score)`, agree = set(added+removed+altered) == set(actual); store nothing
- [X] T005 [P] [US1] (backlog.mg_3022.ac01_intended_and_actual passed, g7-final-2.log) Create tests/core_standalone/scoped_edit_report_check.cpp mode `committed`: an in-memory workspace, a planted scoped proposal rewriting the bass in bars 5-8 (`edit::makeScopedProposal`), accepted with the reporting variant; intended == actual == the ids that differ between the two stored versions; also a planted scoped edit that changes nothing reports intended 0 and actual 0; a list of 25 notes shows 20 ids and "(+5 more)" in `text()`; print `scoped_edit_report_check: OK committed`

## Phase 4: User Story 2 - prior score kept on refusal (P1)

**Independent test**: `backlog.mg_3022.ac01_prior_score_kept_on_refusal`, `backlog.mg_3022.ac01_planted_report_rejected`.

- [X] T006 [US2] (backlog.mg_3022.ac01_prior_score_kept_on_refusal passed, g7-final-2.log) On refusal: `refusal` = the error (code and message as returned, unchanged), actual empty, before/after revision id and `envelopeHash`; `priorKept` = both equal when both reads succeeded, absent otherwise; implement `acceptFromSetReported` the same way around the unchanged `acceptFromSet` (its regen.proposal_* refusals included)
- [X] T007 [US2] (backlog.mg_3022.ac01_prior_score_kept_on_refusal passed, g7-final-2.log) Mode `refused` in tests/core_standalone/scoped_edit_report_check.cpp: three planted refusals (a pad note outside the bars -> ws.service.out_of_scope with the pad note in `outside`; a moved head -> ws.service.stale; a locked note in scope -> the lock refusal); each has actual empty and priorKept true with equal ids and hashes; print `scoped_edit_report_check: OK refused`
- [X] T008 [US2] (backlog.mg_3022.ac01_planted_report_rejected passed, g7-final-2.log) Mode `planted`: an oracle `reportHolds(report, before, after)`; it rejects a report whose actual list misses one changed note and a report claiming priorKept with a moved head, and accepts the real reports; print `scoped_edit_report_check: OK planted`
- [X] T009 [US2] (the three tests registered and ran, g7-final-2.log) Register in tests/regen_scope.cmake: `mg_test_program(mg_core_tests scoped_edit_report_check core_standalone/scoped_edit_report_check.cpp)` (link mg_core, `mg_apply_flags`) and `backlog.mg_3022.ac01_intended_and_actual` (committed), `backlog.mg_3022.ac01_prior_score_kept_on_refusal` (refused), `backlog.mg_3022.ac01_planted_report_rejected` (planted), each with PASS_REGULAR_EXPRESSION `scoped_edit_report_check: OK <mode>`

## Phase 5: Polish

- [X] T010 (index regenerated with the new schema row, ee97214ea1; governance.interface_index 0 defects, g7-gov.log; mg_core_tests already has its honesty entry; no core-step row needed) Regenerate and check the interface index for the new schema literal "mg.ws.scoped_edit_report/1" (MODE=write then MODE=check, "0 defects"); add core-step-dropped rows if the core filter drops the tests; add an honesty-reasons entry for the new driver program
- [X] T011 (built mg_core_tests and mg_oracle_smf, g7-build10.log; the three feature tests, core.regen_scope_standalone, core.regen_scope_oracle and governance.interface_index passed, g7-3022.log; governance.r6_test_honesty lists only programs this slot does not build, none of this feature) Build `mg_core_tests` through the build token; run `ctest -R "^backlog\.mg_3022\.|^core\.regen_scope"` and `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011.

## Parallel opportunities

T005 can be drafted beside T003/T004 (test file).

## Implementation strategy

MVP: US1 and US2 together (one acceptance sentence), then polish.

## Phase 6: Convergence

- [ ] T012 Call the reporting variant acceptScopedProposalReported from a product entry point (the develop-idea panel of the studio window, or the scoped acceptance of a studio command or MCP tool) and show or return the report, with a registered tier_gate test through that entry point, per FR-001..FR-003, FR-005, SC-001, SC-002 (missing)

## Gate 4c review (2026-12-25)

- T012 stays open: acceptScopedProposalReported has no product entry point and no tier_gate test through one.
