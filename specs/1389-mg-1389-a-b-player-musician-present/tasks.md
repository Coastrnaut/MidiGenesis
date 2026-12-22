# Tasks: MG-1389 A/B player, musician: present

**Input**: Design documents from `specs/1389-mg-1389-a-b-player-musician-present/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/ab-player-text.md
**Tests**: requested by the ledger acceptance (named tests with planted faults).

## Phase 1: Setup

- [x] T001 Confirm the residual: read include/midigenesis/orchestration/pairwise_judge.h (PairDecision, OrderVerdict) and include/midigenesis/export/ab_audition.h (AbPair) and note in RESUME.md that no judge line and no raw/aligned label exist in src/gui/ab_audition_panel.cpp

## Phase 2: Foundational

(none: the two stories touch separate core files)

## Phase 3: User Story 1 - A disagreeing judge reads as a tie (P1)

**Goal**: one judge line per decision; a flip never reads as a winner.
**Independent test**: backlog.cap_0099.ac01_show_judge_order_disagreement_tie and its planted variant.

- [x] T002 [US1] Declare `std::string judgeDecisionText(const PairDecision* decision, std::string_view loadedPair = {})` in include/midigenesis/orchestration/pairwise_judge.h and implement it in src/orchestration/pairwise_judge.cpp with every row of data-model.md (none, another pair, flipped tie, flipped escalate, consistent winner A/B, both tie, invalid with order and code, provider_failed/uncertain/abandoned)
- [x] T003 [US1] Write tests/core_standalone/ab_player_text_check.cpp mode `ac01` (4 decision kinds of SC-001 plus escalate and another pair) and `ac01-planted` (a stand-in that skips the disagreement step, rendering a flipped decision as its first order's pick, must be caught by the same oracle)
- [x] T004 [US1] Register backlog.cap_0099.ac01_show_judge_order_disagreement_tie and backlog.cap_0099.ac01_show_judge_order_disagreement_tie_planted in tests/candidate_comparison.cmake (PASS_REGULAR_EXPRESSION, TIMEOUT 300)

## Phase 4: User Story 2 - Raw and aligned renders labelled (P1)

**Goal**: A raw, B aligned with the count, then the changed settings and the tracks only in B.
**Independent test**: backlog.cap_0099.ac02_show_raw_aligned_render_comparison and its planted variant.

- [x] T005 [US2] Declare `std::vector<std::string> abRenderLabels(const AbPair& pair)` in include/midigenesis/export/ab_audition.h and implement it in src/export/ab_audition.cpp ("A (original): raw render, its own settings"; "B (candidate): aligned render, N setting(s) changed to A's" or "no setting changed")
- [x] T006 [US2] Add modes `ac02` (3 pair kinds of SC-003, built with prepareAbPair) and `ac02-planted` (a listing without the label lines must be caught) to tests/core_standalone/ab_player_text_check.cpp
- [x] T007 [US2] Register backlog.cap_0099.ac02_show_raw_aligned_render_comparison and ..._planted in tests/candidate_comparison.cmake

## Phase 5: Panel (both stories)

- [x] T008 [US1] [US2] In src/gui/ab_audition_panel.h/.cpp: a read-only word-wrapped QLabel `abAuditionJudge` (accessible description "Judge reading of this pair"; a label speaks its own text) below the state line; `setJudgeDecision(std::optional<orch::PairDecision>, QString pairId)`, `judgeText()`; the decision is cleared when another pair (another keyB) is loaded; the settings text starts with abRenderLabels lines
- [x] T009 [US1] [US2] Add QTest slot `judgeAndRenderLabels` to tests/gui/test_ab_audition.cpp (string content and accessible name only, no widths) and register gui.ab_audition.judge_and_render_labels in the foreach list of tests/qt/CMakeLists.txt

## Phase 6: Polish

- [x] T010 Add sorted rows for the new Qt-free tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops them (backlog.* names are kept by the core step: check the filter first)
- [x] T011 Build mg_core_tests and mg_studio_tests through the token; run `ctest -R "^(backlog\.cap_0099\.|gui\.ab_audition\.|core\.ab_audition|governance\.(interface_index|r6_test_honesty)$)"`; regenerate the interface index if it reports a defect; add honesty-reasons.json entries if test honesty asks
- [x] T012 Confirm goldens unchanged (`git diff --stat main -- tests/fixtures`), remove RESUME.md at converge

## Dependencies

US1 (T002-T004) and US2 (T005-T007) are independent; T008-T009 need T002 and T005; Polish last.

## Parallel examples

T002 and T005 touch different files and can run in parallel; T003 and T006 share one file (serial).

## Implementation strategy

MVP: US1 core rule and its test; then US2; then the panel; then polish.
