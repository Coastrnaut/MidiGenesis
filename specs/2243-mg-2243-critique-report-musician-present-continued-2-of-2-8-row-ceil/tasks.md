# Tasks: Critique report, musician: present (continued) (MG-2243)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/findings-support.md

## Phase 1: Setup

- [x] T001 Write RESUME.md in specs/2243-mg-2243-critique-report-musician-present-continued-2-of-2-8-row-ceil/ (done, next step, commands)

## Phase 2: User Story 1 - support of a finding (P1)

Goal: every finding shows severity and support. Independent test: core.agent_findings, gui.agent_findings_panel.*

- [x] T002 [US1] Add `std::string supportText() const` to AgentFinding in include/midigenesis/orchestration/agent_findings.h and implement it in src/orchestration/agent_findings.cpp ("confidence C; P of N cited notes present", "confidence C; no notes cited", "confidence not recorded; P of N cited notes present", "support not recorded"; C with 3 significant digits)
- [x] T003 [US1] Write ", support: <supportText()>" right after the severity statement in AgentFinding::text() in src/orchestration/agent_findings.cpp
- [x] T004 [US1] Add the "Support" column right after Severity in src/gui/agent_findings_panel.cpp (6 columns) and update the header comment in src/gui/agent_findings_panel.h
- [x] T005 [US1] Core checks in tests/core_standalone/agent_findings_check.cpp: the four support forms, the text holds both statements; a planted view whose text drops the support is rejected by the same predicate
- [x] T006 [US1] GUI checks in tests/gui/test_agent_findings_panel.cpp: column 1 is "Support" with the expected text; shifted column indexes updated

## Phase 3: User Story 2 - channel overflow fix (P2)

Goal: `mgl.arr.too_many_tracks` has a repair path. Independent test: core.r6_mgl_fixits, core.r6_mgl_fixits_no_new_errors

- [x] T007 [US2] Add fixTooManyTracks to src/mgl/fixits.cpp: MGL text only, no existing CHANNELS statement, insert "CHANNELS REPEAT\n" at the start of the first line whose first word is TRACK; add the code to fixedCodes() and computeFix(); update the code count in include/midigenesis/mgl/fixits.h comment if any
- [x] T008 [US2] Add `mgl.arr.too_many_tracks` to the structural seed list in tests/r6/mgl/fixits/fixit_seeds.h; rerun fixits_check --write and review tests/r6/mgl/fixits/results.json (one new row, every other row unchanged)
- [x] T009 [US2] A focused check in tests/r6/mgl/fixits/fixits_check.cpp: the fix inserts exactly the one line before the first TRACK, a plan with CHANNELS REPEAT gets no fix, and MGL JSON gets no fix

## Phase 4: User Story 3 - whole-song findings (P2)

Goal: whole-song findings keep the view. Independent test: core.agent_findings, gui.agent_findings_panel.*

- [x] T010 [US3] Add `bool wholeSong` to NavigationTarget in include/midigenesis/orchestration/agent_findings.h; set it in resolveTarget (length >= 1, no cited notes, fromBar 1, toBar >= length) and write "<track or all tracks>, whole song" in NavigationTarget::text() in src/orchestration/agent_findings.cpp
- [x] T011 [US3] In AgentFindingsPanel::activateRow (src/gui/agent_findings_panel.cpp): for a whole-song target emit nothing, keep lastTarget() null and set the status "This finding is about the whole song; the view stays where it is."
- [x] T012 [US3] Core checks in tests/core_standalone/agent_findings_check.cpp: whole song for bars 1-L without notes, not for bars 1-L with notes, not for bar 6, not in an empty song
- [x] T013 [US3] GUI check in tests/gui/test_agent_findings_panel.cpp: Enter on a whole-song row emits no navigateRequested and sets the status; a bar row still navigates; register the test in tests/qt/CMakeLists.txt

## Phase 5: User Story 4 - asks already met (P3)

- [x] T014 [US4] Run core.r6_style_bands, core.r6_genre_soft_ranges, cli.r6_critique_check and core.r6_critique_match and record them as the proof of AC-2 and AC-4 in specs/2243-mg-2243-critique-report-musician-present-continued-2-of-2-8-row-ceil/quickstart.md

## Phase 6: Polish

- [x] T015 Build mg_core_tests and mg_studio_tests through the build token; run the quickstart regex and governance.interface_index, governance.r6_test_honesty; record results in quickstart.md
- [x] T016 Delete RESUME.md

## Dependencies

T002 -> T003 -> T005; T004 -> T006; T007 -> T008 -> T009; T010 -> T011 -> T012/T013; all -> T015. US1, US2 and US3 touch disjoint code except agent_findings files (US1, US3: do them in order).

## Parallel examples

T007-T009 (fix list) can run beside T002-T006 (findings view).

## Implementation strategy

MVP is US1; then US3 and US2; US4 is proof only.
