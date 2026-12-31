---
description: "Task list for MG-2468 Extends MG-367 Guided mode"
---

# Tasks: MG-2468 Extends MG-367 Guided mode

**Input**: specs/2468-mg-2468-extends-mg-367-guided-mode/ (spec.md, plan.md, research.md, data-model.md, contracts/)
**Tests**: required (ledger AC tests `backlog.r8_195.ac01..ac04`); written first in each story.

**Feature CTest regex**: `^(core\.guided_mode|core\.guided_edit|core\.mode_transition_matrix|backlog\.r8_195\.ac0[1-4]|gui\.approval_inbox\..*|gui\.menu_letters_free|governance\.(interface_index|r6_test_honesty))$`

**Planted faults** (each must make its test fail):
- PF-1 (AC-1, `backlog.r8_195.ac01`): MG-367 behaviour reverted: `decidePatch` refuses a record carrying `edited_from` (only the original is approvable).
- PF-2 (AC-2, `backlog.r8_195.ac02`): MG-367 behaviour reverted: analysis filled only on request, the inbox row carries no analysis line after refresh.
- PF-3 (AC-3, `backlog.r8_195.ac03`): `planChoiceFor` ignores the digest (an approval carries over to the revised plan).
- PF-4 (AC-4, `backlog.r8_195.ac04`): `storeEditedCandidate` writes the edit on the target branch (main token changes).
- PF-5 (`core.mode_transition_matrix`): one guided cell flipped from gated to allowed in the matrix table.
- PF-6 (`core.guided_edit`): `edited_from` written as an empty member on ordinary records (old record hash changes).

**Split**: Phases 2-4 and 6 = **MG-2468a core**; Phase 5 and the studio parts of Phase 7 = **MG-2468b studio** (needs 2468a). T012 is mg_core code but ships with 2468b, its only reader being the inbox.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Register new Qt-free check programs `guided_edit_check` and `mode_matrix_check` with `mg_test_program(mg_core_tests ...)` in tests/orchestration/CMakeLists.txt (tests `core.guided_edit`, `core.mode_transition_matrix`, `backlog.r8_195.ac03`, `backlog.r8_195.ac04`; PASS_REGULAR_EXPRESSION "<name>: OK") (reader tick00, 2026-12-24: tests/orchestration/CMakeLists.txt:90-105; all four Passed in gate 2)
- [X] T002 [P] Add rows for any new test the gate core filter drops to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted), and honesty entries for new driver programs to tests/r6/end_user_paths/honesty-reasons.json (reader tick00, 2026-12-24: tests/governance/gate_core_step/core-step-dropped-tests.tsv:652-654; programs covered by the mg_core_tests entry, governance.r6_test_honesty Passed in gate 2)

## Phase 2: Foundational (2468a)

- [X] T003 Add optional `std::optional<std::string> editedFrom` to `CandidateRecord` in include/midigenesis/orchestration/candidate_store.h; write JSON member `edited_from` only when set and read it when present in src/orchestration/candidates/candidate_store.cpp (records without it keep their exact bytes and hashes) (reader tick00, 2026-12-24: include/midigenesis/orchestration/candidate_store.h:84, src/orchestration/candidates/candidate_store.cpp:197, :252; core.guided_edit Passed in gate 2)
- [X] T004 Add optional `std::string editedFrom` to `ModeDecision` in include/midigenesis/orchestration/guided_mode.h; `modeDecisionToJson` writes `edited_from` only when non-empty, `modeDecisionFromJson` reads it when present (src/orchestration/guided_mode.cpp) (reader tick00, 2026-12-24: include/midigenesis/orchestration/guided_mode.h:55, src/orchestration/guided_mode.cpp:90, :124)

## Phase 3: User Story 1 - Edit a candidate before I accept it (P1, 2468a core) MVP

**Independent test**: `core.guided_edit` and `backlog.r8_195.ac01` (core half)

- [X] T005 [US1] Write tests/core_standalone/guided_edit_check.cpp first: store a mock candidate for a guided task waiting approval; edit one note; approve; assert one new target version equal to the edit, decision `candidate` = edited hash and `edited_from` = original hash, original record unchanged; discard path stores nothing; stale base refused with nothing stored; lock-breaking edit refused `cand.edit.lock`; agent/system refused `orch.guided.not_permitted`; identical edit returns the original with `created = false`; two edits of one candidate are both stored and the newest undecided one is offered; no dispatch intent or request-journal attempt is created (FR-014); an old record and old decision event (no member) load and decide as in MG-367 (PF-1, PF-6) (reader tick00, 2026-12-24: tests/core_standalone/guided_edit_check.cpp; core.guided_edit Passed in gate 2)
- [X] T006 [US1] Implement `storeEditedCandidate` (contract contracts/edited-candidate.md: person only; original "stored, verified, undecided" and task `waiting_approval` else `cand.edit.not_waiting`; same validation as `storeIngestedCandidate` else `cand.edit.invalid`; `checkLocksBeforeSaving(base, edited)` else `cand.edit.lock`; person version on the original's draft branch; record copies the original's role, mock flag, base revision and token) in src/orchestration/candidates/candidate_store.cpp with its declaration in include/midigenesis/orchestration/candidate_store.h (reader tick00, 2026-12-24: src/orchestration/candidates/candidate_store.cpp:348, include/midigenesis/orchestration/candidate_store.h:127)
- [X] T007 [US1] Let `decideCandidate` / `GuidedMode::decidePatch` accept an edited record and copy its `edited_from` into the decision in src/orchestration/guided_mode.cpp (reader tick00, 2026-12-24: src/orchestration/guided_mode.cpp:242)
- [X] T008 [US1] Register `backlog.r8_195.ac01` running the edit scenario of guided_edit_check in tests/orchestration/CMakeLists.txt (reader tick00, 2026-12-24: tests/orchestration/CMakeLists.txt:97-98; backlog.r8_195.ac01 Passed in gate 2)

## Phase 4: User Story 3 - Plan revisions need a new approval (P2, 2468a core)

**Independent test**: `backlog.r8_195.ac03`

- [X] T009 [US3] Extend tests/core_standalone/guided_mode_check.cpp with an `ac03` mode: approve, revise the plan keeping its title, start refused `orch.guided.plan_pending`; re-approve, start accepted, both approvals listed with their own digests; approve then record revise on the same digest, start refused (PF-3) (reader tick00, 2026-12-24: tests/core_standalone/guided_mode_check.cpp:27-69; backlog.r8_195.ac03 Passed in gate 2)
- [X] T010 [US3] Register `backlog.r8_195.ac03` (guided_mode_check ac03) in tests/orchestration/CMakeLists.txt; no product change expected (research.md R5); if the test shows a gap, fix it in src/orchestration/guided_mode.cpp (reader tick00, 2026-12-24: tests/orchestration/CMakeLists.txt:90-91; backlog.r8_195.ac03 Passed in gate 2)

## Phase 5: User Story 2 - Analysis runs by itself in guided mode (P1, 2468b studio)

**Independent test**: `backlog.r8_195.ac02` and `gui.approval_inbox.auto_analysis`

- [X] T011 [P] [US2] Write the Qt test slot `autoAnalysis` in tests/gui/test_approval_inbox_panel.cpp first (offscreen): guided session with a mock candidate, `refresh()`, row text contains "Analysis:" with counts, tracks, lock result and measures or "measures not available"; zero provider calls; a collaborative session's row unchanged; a damaged candidate's row names the failure and Approve stays disabled (PF-2) (reader tick00, 2026-12-24: tests/gui/test_approval_inbox_panel.cpp:466; gui.approval_inbox.auto_analysis Passed in gate 2)
- [X] T012 [US2] Add `CandidateAnalysis` (in memory) to `InboxItem` in include/midigenesis/orchestration/approval_inbox.h and fill it in `buildApprovalInbox` for guided patch items from the stored `CandidateRecord.evaluation` plus `checkLocksBeforeSaving` (src/orchestration/approval_inbox.cpp); include it in `InboxItem::text()`; list earlier edits of the same candidate as superseded (reader tick00, 2026-12-24: include/midigenesis/orchestration/approval_inbox.h CandidateAnalysis, src/orchestration/approval_inbox.cpp:52-80, :160)
- [X] T013 [US2] Register `backlog.r8_195.ac02` and `gui.approval_inbox.auto_analysis` (mg_studio_tests test_approval_inbox_panel autoAnalysis) in tests/qt/CMakeLists.txt (reader tick00, 2026-12-24: tests/qt/CMakeLists.txt:1206; both Passed in gate 2)

## Phase 6: User Story 4 - Main branch never touched; matrix (P2, 2468a core)

**Independent test**: `backlog.r8_195.ac04`, `core.mode_transition_matrix`

- [X] T014 [P] [US4] Write tests/core_standalone/mode_matrix_check.cpp first: walk every cell of `modeTransitionMatrix()` against the real guided, collaborative and autonomous `checkTransition` (0 mismatches, PF-5); policy version N kept by a running task after N+1 is saved via `RunPolicyService::effectiveFor`, a later task gets N+1 (reader tick00, 2026-12-24: tests/core_standalone/mode_matrix_check.cpp:133-136; core.mode_transition_matrix Passed in gate 2)
- [X] T015 [US4] Add the main-token guard mode `ac04` to tests/core_standalone/guided_edit_check.cpp: record main token and target head, ingest three mock candidates, build the inbox (analysis), edit one; tokens unchanged byte for byte (PF-4) (reader tick00, 2026-12-24: tests/core_standalone/guided_edit_check.cpp:264; backlog.r8_195.ac04 Passed in gate 2)
- [X] T016 [US4] Implement include/midigenesis/orchestration/mode_matrix.h and src/orchestration/mode_matrix.cpp (contract contracts/mode-transition-matrix.md; cells over `taskTransitionTable()` x three modes) and add the source to the mg_core source list (reader tick00, 2026-12-24: include/midigenesis/orchestration/mode_matrix.h, src/orchestration/mode_matrix.cpp:8; core.mode_transition_matrix Passed in gate 2)
- [X] T017 [US4] Register `core.mode_transition_matrix` and `backlog.r8_195.ac04` in tests/orchestration/CMakeLists.txt (reader tick00, 2026-12-24: tests/orchestration/CMakeLists.txt:99-105; both Passed in gate 2)

## Phase 7: Studio edit flow (US1 studio half, 2468b)

- [X] T018 [P] [US1] Write the Qt slot `editCandidate` in tests/gui/test_approval_inbox_panel.cpp first: Alt+I opens the edit dialog on a guided patch row; Save stores an edit (row says "edited by you from <role>'s candidate"); Approve (Alt+A) commits it; Alt+Y discards an undecided edit; Escape cancels and focus returns to the row; agent-free; zero provider calls (reader tick00, 2026-12-24: tests/gui/test_approval_inbox_panel.cpp:537; gui.approval_inbox.edit_candidate Passed in gate 2)
- [X] T019 [US1] Add "Edit candidate (Alt+I)" and "Discard edit (Alt+Y)" buttons with QShortcuts and accessible names, and a modal edit dialog hosting the layered roll editor on a copy of the candidate composition, in src/gui/approval_inbox_panel.h and src/gui/approval_inbox_panel.cpp; Save calls `storeEditedCandidate` (reader tick00, 2026-12-24: src/gui/approval_inbox_panel.cpp:96-134, :297-298, :335)
- [X] T020 [US1] Register `gui.approval_inbox.edit_candidate` in tests/qt/CMakeLists.txt (reader tick00, 2026-12-24: tests/qt/CMakeLists.txt:1207; Passed in gate 2)
- [X] T021 [US1] Add Approval inbox rows for Alt+I and Alt+Y to tools/repo_check/data/ux/keyboard.md; `gui.menu_letters_free` stays green (reader tick00, 2026-12-24: tools/repo_check/data/ux/keyboard.md:156-157; gui.menu_letters_free Passed in gate 2)

## Phase 8: Polish

- [X] T022 Regenerate tests/resources/generated/reference/interfaces/interface-index.json if a schema literal or studio action is added (MODE=write then MODE=check: 0 defects) (reader tick00, 2026-12-24: governance.interface_index Passed in gate 2)
- [X] T023 Run the feature CTest regex above through the test token; record results in quickstart.md (2026-12-30: gate run 20261230T071838Z at 28eb1d3d34, test-product.log: all 14 tests of the regex Passed; results in quickstart.md)

## Dependencies

- Phase 2 before all stories. US1 core (Phase 3) before US4's T015 and before Phase 7. US3 independent. US2 independent of US1 core except the shared `InboxItem` text.
- 2468b (Phases 5, 7, T021) needs 2468a merged.

## Parallel examples

- T011, T014 and T018 are test files in different folders: write in parallel.
- T009 (guided_mode_check) and T005 (guided_edit_check) in parallel.

## Implementation strategy

MVP = Phases 1-3 (core edit and approval). Then US3, US4 (finishing 2468a), then 2468b studio phases.
