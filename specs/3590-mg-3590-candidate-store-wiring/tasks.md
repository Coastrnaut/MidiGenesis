# Tasks: Candidate store, theme clone and person-only promotion wired into the studio and MCP (MG-3590)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/candidate-flow.md, quickstart.md
**Tests**: requested (SC-001..SC-005); written beside the code, targeted tests only (Release).

## Phase 1: Setup

- [X] T001 Register `core.candidate_flow` (tests/core), `mcp.candidate_record_tools` (tests/mcp) and `gui.candidate_flow` (tests/gui, offscreen, TIMEOUT 300); new orchestration sources join mg_core through the module glob (re-run `cmake --preset`)

## Phase 2: Foundational

- [X] T002 Add `mg.candidate/2` to src/orchestration/candidates/candidate_store.cpp and include/midigenesis/orchestration/candidate_store.h: MG-3578 fields (id = record hash, parentIds, tool, toolVersion >= 1, parameters sorted with no credentials/prompts/transcripts, seed, baseToken, baseHash, resultHash, scope, added[], removed[], approval) plus `source` (`ai_verb|variant|tool|autonomy`), `branch`, `createdAt`, `extraProtected[]`; `mg.candidate/1` still reads, flagged `legacy: true`
- [X] T003 Write include/midigenesis/orchestration/candidate_flow.h and src/orchestration/candidates/candidate_flow.cpp: keep, list, apply (reserve → workspace commit with base token → confirm; release on commit failure), discard, undo, per contracts/candidate-flow.md; `candidate.orphan` when the base version is unreachable; reservations never saved; reopen rule of FR-014 (approved only when head score hash equals the result hash and the change label names the id)
- [X] T004 [P] Tests in tests/core/test_candidate_flow.cpp: every contract row; save/reopen keeps ids and records; reopen never applies; crash-window cases (label present and absent); v1 legacy read-only; undo restores the base hash; two flows on one workspace (two windows): apply in one gives candidate.applied or candidate.stale in the other

## Phase 3: User Story 1 - Every proposed change is a stored candidate (P1)

- [X] T005 [US1] Route generate-class tool results through CandidateFlow.keep in src/mcp/tools/generator_tools.cpp and the other generate-class tool files named by src/mcp/write_class.cpp (no tool writes the song)
- [X] T006 [US1] Studio candidate list in src/gui/candidate_browser_panel.cpp: id, source, tool, scope, state (open/approved/orphan/legacy); Apply shows the diff first; Discard; Undo
- [X] T007 [P] [US1] Registry check in tests/core/test_candidate_flow.cpp: every generate-class tool and product proposer reaches the song only through CandidateFlow.apply (SC-001)

## Phase 4: User Story 2 - Use variant through the store (P1)

- [X] T008 [US2] In src/gui/panels.cpp and src/orchestration/variants/variant_jobs.cpp keep the variant adoption as a candidate with tool `variant.use` and apply it through CandidateFlow; keep `variant.stale`, `variant.unknown`, `variant.refused`
- [X] T009 [P] [US2] GUI tests in tests/gui/test_candidate_flow_gui.cpp: use variant (one candidate, only changed parts taken); hand edit then use variant gives variant.stale and no apply

## Phase 5: User Story 3 - MCP candidate tools carry the record (P1)

- [X] T010 [US3] In src/mcp/tools/workspace_tools.cpp make candidate.create/list/discard use CandidateFlow and return the record fields; argument names unchanged; no new tool
- [X] T011 [P] [US3] Tests in tests/mcp/test_candidate_record_tools.cpp: create/list/discard record fields; discard of approved → candidate.approved; AI caller merge/promote → mcp.tool.host_control_closed; with --grant-merge open; tool count unchanged

## Phase 6: User Story 5 - Promotion and merge stay with the person (P1)

- [X] T012 [US5] In src/orchestration/autonomy/autonomy_loop.cpp record kept steps as candidates on the draft branch (source `autonomy`); main unchanged; promotion stays the person's (orch.auto.promotion_refused)
- [X] T013 [P] [US5] Tests in tests/core/test_candidate_flow.cpp: run leaves main unchanged; resume applies stale → candidate.stale, applied → candidate.applied; person's promote records the approver

## Phase 7: User Story 4 - Edit one cell of a shared theme (P2)

- [X] T014 [US4] For motif edits scoped to one cell, call cloneThemeForCell (include/midigenesis/mgl/theme_isolation.h) on the candidate's plan copy before the edit; preview note "theme cloned for <track>/<section>"; MG-3577 refusals (mgl.clone.*) stage nothing
- [X] T015 [P] [US4] Tests in tests/core/test_candidate_flow.cpp: other consumers unchanged in the result; via-phrase refusal; song unchanged until Apply

## Phase 8: Polish

- [X] T016 Portable archive includes mg.candidate/2 records (FR-004); existing project fixtures open with 0 differences (FR-011, SC-005)
- [X] T017 Audit rows in tests/test-audit.tsv; targeted tests of quickstart plus `^(governance|docs)\.` and the touched mcp, gui, core areas

## Dependencies

T001 → T002 → T003 → all stories. US1..US5 independent after T003 (US2 needs the GUI from T006 only for the list view). MG-3589 consumes T003.

## Parallel examples

T004, T007, T009, T011, T013, T015 are tests in separate sections/files.

## Implementation strategy

MVP: T002..T006 (store, flow, studio list). Then US2, US3, US5, US4.

## Phase 9: Convergence

- [X] T018 Dock CandidateFlowPanel (src/gui/candidate_flow_panel.cpp) in the studio beside the MG-497 candidate browser so the person reaches list, Apply, Discard and Undo from the window per FR-001 (partial) (composer tab "Kept candidates", MG-3589 amendments/002.md item 6)
- [X] T019 Add the AI-caller rows to tests/unit/test_mcp_candidate_record.cpp (merge/promote refused with mcp.tool.host_control_closed, open with --grant-merge, tool count unchanged) and record the test names test_mcp_candidate_record and test_candidate_flow_gui in amendments/001.md per T011 (partial)

Amendment 002 records where T001, T005, T008, T011-T017 and T019 landed, and which tasks existing tests already meet.
