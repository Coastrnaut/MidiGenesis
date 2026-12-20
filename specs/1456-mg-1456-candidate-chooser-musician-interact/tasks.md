# Tasks: Candidate chooser interactions (MG-1456, CAP-0135)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/interactions.md](contracts/interactions.md)
**Tests**: requested by the acceptance criteria (four named tests), planted and synthetic fixtures only.

## Phase 1: Setup

- [ ] T001 Register the four tests: core.findings.stage_register_fix in tests/candidate_comparison.cmake (PASS_REGULAR_EXPRESSION "register_fix_check: OK", TIMEOUT 300); gui.candidate_browser.archive_order, gui.candidate_browser.empty_starts_generation and gui.approval_inbox.recovered_separate as offscreen aliases in tests/qt/CMakeLists.txt

## Phase 2: User Story 1 - Diverse archive in its own order (P1)

**Independent test**: gui.candidate_browser.archive_order

- [ ] T002 [US1] Add setArchive, archiveRowCount, archiveRowText, auditionArchive, the archive table candidateBrowserArchive, the button candidateBrowserAudition "Audition (Alt+L)" and the signal auditionRequested(revision) in src/gui/candidate_browser_panel.h and src/gui/candidate_browser_panel.cpp (rows in report order: place, "best" or "kept for difference", version, similarity; an unreadable version is listed with its reason and its audition refused; audition writes nothing)
- [ ] T003 [US1] Add slot archiveOrder in tests/gui/test_candidate_browser_panel.cpp: three planted versions, a hand-built ArchiveReport, rows in report order, audition emits each revision, heads and event count unchanged, an unknown revision refused

## Phase 3: User Story 2 - Recovered candidates stay apart (P1)

**Independent test**: gui.approval_inbox.recovered_separate

- [ ] T004 [US2] Add ApprovalInbox::recovered (undecided stored candidates of Interrupted or Uncertain tasks in sessions that are not cancelled or completed; never in items), RecoveredPromotion and ApprovalInboxActions::promoteRecovered (Draft branch "recovered/<task key>" with -2, -3 when taken, head = the candidate's version, as the person; errors orch.inbox.not_permitted, orch.inbox.not_recovered, orch.inbox.gone) in include/midigenesis/orchestration/approval_inbox.h and src/orchestration/approval_inbox.cpp
- [ ] T005 [US2] Add the recovered list approvalInboxRecovered with heading "Recovered after an interruption (not approved; promote to review)", recoveredCount, recoveredTexts, selectRecovered, button approvalInboxPromote "Promote to a branch (Alt+O)" and promoteRecoveredSelected in src/gui/approval_inbox_panel.h and src/gui/approval_inbox_panel.cpp
- [ ] T006 [US2] Add slot recoveredSeparate in tests/gui/test_approval_inbox_panel.cpp: a running task with a stored candidate, recoverAfterRestart, the candidate only in the recovered list with task, role and provider; nothing moved on re-read; agent refused; promotion makes recovered/<key> at the candidate version, the session branch unchanged, the candidate still undecided

## Phase 4: User Story 3 - Stage a register fix (P2)

**Independent test**: core.findings.stage_register_fix

- [ ] T007 [US3] Add include/midigenesis/orchestration/register_fix.h and src/orchestration/register_fix.cpp: StagedRegisterFix and stageRegisterFix(service, branch, actor) (attached plan required; first lint.band.sustained_overlap; tries planRegisters suggestion for each part, then +12, -12, +24, -24 of the second then the first part; Draft branch "fix/register-<track>" from the head only after a try lints clean; compilePlan seed 1; errors orch.fix.not_permitted, orch.fix.no_plan, orch.fix.no_finding, orch.fix.no_band)
- [ ] T008 [US3] Add tests/core_standalone/register_fix_check.cpp: a planted plan with two sustained pad parts in one band, compiled and attached; stage the fix; the proposal's plan has no band finding for the pair; the head of main is byte-identical; the fix branch is a Draft whose head is an mgl_compile version by the person; refusals for no plan, no finding and an agent actor store nothing

## Phase 5: User Story 4 - Start from an empty panel (P2)

**Independent test**: gui.candidate_browser.empty_starts_generation

- [ ] T009 [US4] Add setSelection, the button candidateBrowserGenerate "Generate candidates for the selection (Alt+G)" visible only with zero stored candidates, and the signal generationRequested(tracks, fromBar, toBar) (0, 0 = whole song) in src/gui/candidate_browser_panel.h and src/gui/candidate_browser_panel.cpp
- [ ] T010 [US4] Add slot emptyStartsGeneration in tests/gui/test_candidate_browser_panel.cpp: empty song shows the action naming the selection; Alt+G emits exactly the selection; no selection emits the whole song; with a stored candidate the action is hidden

## Phase 6: Polish

- [ ] T011 Reconfigure, build mg_core_tests and mg_studio_tests through the build token and run the four tests through the test token (Qt offscreen)

## Dependencies

T001 first. US1, US2, US3, US4 are independent; T002 and T009 share the browser panel files (sequential). T011 last.

## Parallel example

T004 (core inbox), T007 (register fix) and T002 (browser panel) touch disjoint files.

## Strategy

MVP: US1 and US2 (P1), then US3 and US4.
