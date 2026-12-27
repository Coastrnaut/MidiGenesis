# Tasks: A detached plan stays detached after a candidate is applied (MG-4053)

**Input**: specs/4053-mg-4053-apply-detaches-plan-copy/ (spec.md, plan.md, research.md, data-model.md, contracts/apply-rule.md,
quickstart.md)
**Tests**: requested (spec FR-008: person's-way test with a planted fault). Tests are written before the code.
**Branch**: fix/recheck-studio-2 (slot 7). Build and run wait for the combined build the lead scheduled.

## Phase 1: Setup

- [X] T001 Confirm the fault and the call sites against research R1 in src/workspace/envelope.cpp (applyManualEdit),
  src/workspace/commands.cpp (changeFrom) and src/workspace/document_bridge.cpp (envelopeWithScore); note any drift in
  research.md

## Phase 2: Foundational

- [X] T002 Write the planted-fault patch `slot7-plant-4053.patch` in the scratch folder: under `MG_PLANT_MG4053` the two
  changed paths keep the old behaviour (detached state set by hand, the score's "mgl.plan" kept); it is never committed

## Phase 3: User Story 1 - Applying a candidate detaches the plan in the workbench (P1)

**Goal**: after a kept candidate (or a proposed score) is applied the workbench says the plan is detached and offers no
proposals; only loading the plan again attaches it.
**Independent test**: `backlog.mg4053.ac01_apply_detaches_plan` (studio panels on a song workspace, offscreen, no provider).

- [X] T003 [US1] Write tests/gui/test_mg4053_apply_detaches_plan.cpp slot `applyDetachesPlan`: StudioDocument attached to
  a temporary song workspace, ComposerWorkbench::loadPlanText (planStatus attached), a kept candidate that changes notes
  (CandidateFlow::keep), CandidateFlowPanel requestApply + confirmApply; then the document follows the stored head and the
  workbench status contains "The plan is detached" and the reason "candidate <id> applied", generateProposals offers
  nothing from the old plan, the head envelope's planState is detached and its score has no "mgl.plan"; a second applied
  candidate stays detached with the first reason; loadPlanText again gives attached
- [X] T004 [US1] In the same file slot `sameMusicStaysAttached`: a kept candidate whose notes equal the head's is applied;
  the plan stays attached and "mgl.plan" stays (clarified rule)
- [X] T005 [US1] Register the slots in tests/qt/CMakeLists.txt as `backlog.mg4053.ac01_apply_detaches_plan;applyDetachesPlan`
  and `backlog.mg4053.ac01_same_music_stays_attached;sameMusicStaysAttached` (RESOURCE_LOCK qt-offscreen, TIMEOUT 300,
  offscreen environment, as the MG-4049 block)
- [X] T006 [US1] Change applyManualEdit in src/workspace/envelope.cpp: keep the two lock checks, then return
  `envelopeWithScore(base, std::move(edited), std::move(reason))`; include "midigenesis/workspace/document_bridge.h"
- [X] T007 [US1] Change changeFrom in src/workspace/commands.cpp: for a given score, `req.proposed =
  unwrap(envelopeWithScore(s.envelope, score, reason))`, keeping the parameter errors and the change kinds as they are

## Phase 4: User Story 2 - Undo brings the attached plan back (P2)

**Goal**: Undo of the apply restores the whole version before it; Redo brings the detached version back.
**Independent test**: `backlog.mg4053.ac02_undo_brings_plan_back`.

- [X] T008 [US2] In tests/gui/test_mg4053_apply_detaches_plan.cpp slot `undoBringsPlanBack`: after the apply of T003,
  CandidateFlowPanel::undoSelected (and in a second pass the studio's Undo, StudioDocument undo) gives a head whose envelope
  hash equals the version before the apply, planState attached, "mgl.plan" present, the workbench showing the plan live;
  Redo (where the document offers it) gives detached again
- [X] T009 [US2] Register `backlog.mg4053.ac02_undo_brings_plan_back;undoBringsPlanBack` in tests/qt/CMakeLists.txt

## Phase 5: User Story 3 - The other ways and old songs (P3)

**Goal**: the re-imported candidate, the MIDI/MusicXML re-import and change.stage/change.commit with a score follow the
same rule; old stored versions are unchanged.
**Independent test**: `backlog.mg4053.ac03_apply_rule_core` (Qt-free, mg_core_tests).

- [X] T010 [P] [US3] Write tests/core_standalone/mg4053_apply_rule_check.cpp: for an attached base and changed music,
  applyManualEdit and executeCommand("change.commit" with a score) give the same planState, detachReason rule and no
  "mgl.plan" as envelopeWithScore; same music stays attached through both; an already detached base with a mirror loses
  it and keeps its first reason; no plan adds nothing; locked material refused with ws.envelope.locked; a stale base token
  refused; an old stored detached version that still holds "mgl.plan" decodes to the same bytes and score; prints
  "mg4053_apply_rule ac03: OK"
- [X] T011 [US3] Register it in tests/workspace/CMakeLists.txt (mg_test_program on mg_core_tests, link mg_core,
  mg_apply_flags, add_test `backlog.mg4053.ac03_apply_rule_core`, PASS_REGULAR_EXPRESSION "mg4053_apply_rule ac03: OK")
  and add its sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T012 [US3] Name the differences (research R3) in specs/4053-mg-4053-apply-detaches-plan-copy/research.md and check
  the existing callers' tests that read "mgl.plan" after an edit (tests/cli/studio/reports/song_plan_reports_check.cpp,
  tests/core_standalone/workspace_envelope_check.cpp, tests/core/test_candidate_flow.cpp) for an assertion this changes;
  update only an assertion that encoded the old mirror, with a comment naming MG-4053

## Phase 6: Polish

- [X] T013 Build (one combined build with the lead's other targets: mg_studio_tests, mg_core_tests) and run
  `^backlog\.mg4053\.` plus the neighbours of quickstart.md; apply `slot7-plant-4053.patch`, rebuild, confirm ac01 and ac03
  fail, revert it
- [X] T014 Commit tests and code in scoped commits; no ledger write

## Dependencies

- T001 -> T002 -> US1 (T003-T007) -> US2 (T008-T009); US3 (T010-T012) depends only on T006/T007.
- Tests (T003, T004, T008, T010) are written before the code changes (T006, T007).
- T013 needs the build token and the combined build; T014 after each logical unit.

## Parallel opportunities

- T010 (core check) can be written beside T003/T004 (different files).
- T005, T009 and T011 touch different CMake files.

## Implementation strategy

MVP is US1 (the workbench says detached after an apply). US2 needs no code. US3 proves the other ways and old songs.
