# Tasks: A paid AI edit that changes only controllers or bends can be kept and applied (MG-4133)

**Input**: specs/4133-mg-4133-ai-controller-change-can-be-kept/ (spec, plan, research, contracts)
**Tests**: requested (the lead's brief: a test on the person's way for each AC, with planted faults).
**Shared**: MG-4132 T002/T003 (songChanges, songChangeText, songContentHash, resultContent).

## Phase 1: Setup

- [X] T001 Read src/gui/ai_verb_panel.cpp (reply, keep at 540-565), src/gui/ai_verb_preview.cpp/.h, tests/gui/test_ai_verbs_gui.cpp and its reply fixtures (tests/fixtures/ai_verbs/replies/), and tests/mgl/chart_patch_check.cpp (core 367-369 and the cli mode)

## Phase 2: Foundational

- [X] T002 Stand-in replies tests/fixtures/ai_verbs/replies/section_controller.txt (section_noop.txt plus a `CC 11 1 40 100 4` line) and section_bend.txt (section_noop.txt plus a `BEND 1 0 2 4` line)

## Phase 3: User Story 1 - A controller-only AI edit is kept, applied and undone (P1)

**Independent test**: the AI verb panel offscreen with a controller-only and a bend-only stand-in reply.

- [X] T003 [P] [US1] Core cases in tests/core_standalone/candidate_record_check.cpp: keep of a controller-only and a bend-only result succeeds, carries resultContent, two such results get distinct ids; apply and undo restore the old controllers
- [X] T004 [P] [US1] Panel cases in tests/gui/test_ai_verbs_gui.cpp: sentence with "controller" (and one with "bend"), the stand-in reply is kept ("Kept as candidate" and "changes: controllers" in the preview), Apply writes the new controller events, Undo through the flow restores them
- [X] T005 [P] [US1] tests/mgl/chart_patch_check.cpp: the controller-only patch (core mode, line 367) is now staged; the cli mode (`studio chart patch`) stages a controller-only patch with exit 0
- [X] T006 [US1] CandidateStore::store in src/generators/candidate_record.cpp: `candidate.unchanged` only when songChanges is empty ("this candidate changes nothing in the song"); resultContent set when a kind other than notes differs
- [X] T007 [US1] src/gui/ai_verb_panel.cpp: kept line "Kept as candidate <id12> (changes: <kinds>)"

## Phase 4: User Story 2 - A reply that changes nothing is still refused (P1)

- [X] T008 [P] [US2] Core case in tests/core_standalone/candidate_record_check.cpp: a result equal to its base except the id counter is refused `candidate.unchanged` with "changes nothing in the song"
- [X] T009 [P] [US2] Panel case in tests/gui/test_ai_verbs_gui.cpp: section_noop is still refused before keeping (ai.verb.no_op, as today) and nothing is kept

## Phase 5: User Story 3 - A reply that cannot be kept stays readable (P2)

- [X] T010 [P] [US3] Panel case in tests/gui/test_ai_verbs_gui.cpp: the controller reply kept once, then the same request and reply again: refused `candidate.duplicate`; the preview still shows the reply with "Not kept (candidate.duplicate)", Apply off, Cancel on, the outcome "refused" recorded, the mock's sent-request count unchanged after the refusal
- [X] T011 [US3] src/gui/ai_verb_preview.cpp/.h: `show(check, note, keptOk)`; Apply off when keptOk is false
- [X] T012 [US3] src/gui/ai_verb_panel.cpp: on a keep refusal, record "refused", show the preview with "Not kept (<code>): <reason>" and keptOk false, status "The result could not be kept (<code>): <reason>. The song is unchanged; nothing is sent again."; no reset of the shown reply

## Phase 6: Polish and proof

- [X] T013 Build `mg_core_tests` then `test_ai_verbs_gui` (named one after another); exe times newer than the sources
- [X] T014 Run `^(core\.candidate_records|test_ai_verbs_gui|core\.chart_patch|cli\.studio\.chart_patch|core\.ai_verbs.*|test_candidate_flow_gui)$`; record results in research.md
- [X] T015 Planted faults P3 (store unchanged by note hash) and P5 (panel clears the reply on a refusal): each makes its tests fail; reverted; clean rebuild passes; recorded in research.md R4
- [X] T016 analysis.md with the FR/SC/AC table (file:line)

## Dependencies

MG-4132 T002/T003 -> T002 -> US1 (T003-T007) -> US2 (T008-T009) and US3 (T010-T012) -> T013 -> T014 -> T015 -> T016.

## Parallel examples

T003/T008 (core file), T004/T009/T010 (GUI file) and T005 (chart patch file) are in different files.

## Implementation strategy

MVP: US1 (the paid answer is kept and usable); US2 and US3 in the same build.

## Phase 7: Convergence

- [X] T017 Set resultContent in CandidateStore::store (src/generators/candidate_record.cpp:174) whenever the result differs from its base in anything besides notes, the chart's stored text included, independent of the kinds' wording; core case: two candidates with equal notes and different chart text get distinct ids, a notes-only one without chart text keeps today's text, per FR-002 (contradicts)
- [X] T018 Check in tests/gui/test_ai_verbs_gui.cpp (sectionEditInThreeActions) that a kept note edit names "notes" in the kept line, per Edge case "notes and controllers" (partial)
- [X] T019 Justify the "Changes: <kinds>" line of the Kept candidates Apply preview (src/gui/candidate_flow_panel.cpp:154) against AC-1 "shown as such" in research.md, or remove it, per AC-1 (unrequested)

## Phase 8: Reader's findings (2026-12-22, by reading)

- [X] T020 (run 2026-12-24, slot-2b at e184ec5595: storeThatCannotBeOpened now uses MemoryWorkspaceStore::failSubjectReadsForTest and passes with test_ai_verbs_gui, core.chart_patch and cli.studio.chart_patch, group-logs/g3/test-green-1.log; planted-4133-p8-apply-on turns storeThatCannotBeOpened and notKeptReplyStaysReadable red, spec-handover/4133-plants-run-2026-12-24/test-plantA.log) When the kept candidates cannot be opened, the reply takes the not-kept path: shown with "Not kept (<code>): <reason>", Apply off, the reason in the status, nothing resent (src/gui/ai_verb_panel.cpp); panel case storeThatCannotBeOpened in tests/gui/test_ai_verbs_gui.cpp; planted fault P8 (Apply left on) caught, per FR-005 (its test must be written anew at the merge: MG-4186 sets a damaged record aside, so the store of the old test opens; slot6-ctest-4265.log)
