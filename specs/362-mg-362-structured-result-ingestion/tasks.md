# Tasks: MG-362 Structured result ingestion

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/result-ingestion.md, quickstart.md
**Tests**: required (constitution V, test-first). Red-phase log in `.autonomy/evidence/MG-362/` before implementation.

## Phase 1: Setup

- [X] T001 Merge main until the MG-357..361 headers exist (`include/midigenesis/orchestration/task_assignment.h`, `include/midigenesis/mcp/role_tools.h`) in the worktree
- [X] T002 Declare the contract API (types, constants, function signatures, no bodies beyond stubs returning quarantine) in include/midigenesis/orchestration/result_ingestion.h and src/orchestration/result_ingestion.cpp so tests compile

## Phase 2: Foundational

- [X] T003 Register `core.result_ingestion` (tests/core_standalone/result_ingestion_check.cpp, mg_core only) in tests/CMakeLists.txt with PASS_REGULAR_EXPRESSION "result_ingestion_check: OK"

## Phase 3: User Story 1 - A role's musical answer is checked (P1) MVP

**Goal**: valid replies become candidates; invalid ones are quarantined. **Independent test**: fixture replies on a known song.

- [X] T004 [P] [US1] Write tests/unit/test_result_ingestion.cpp: valid add/remove/modify accepted, candidate equals an independently built oracle (base + notes with ids nextId, nextId+1), footprint cells exactly the touched (track, bar), stable hash, base unchanged
- [X] T005 [P] [US1] Add >= 20 invalid fixtures to tests/unit/test_result_ingestion.cpp: provider failure, oversized text, invalid UTF-8/control, injection marker, malformed JSON, schema (wrong const, extra property, missing field), pitch 130, velocity 0, duration 0, negative start, unknown track, ambiguous track, unknown note id, duplicate id (remove+modify), modify-twice, out-of-scope bar, out-of-scope track, move out of scope, locked note, locked track add, > 512 operations, out-of-scope finding; each with its expected code
- [X] T006 [P] [US1] Write the Qt-free check tests/core_standalone/result_ingestion_check.cpp (one valid, three invalid, determinism)
- [X] T007 [US1] Run the tests (red phase) and save the log to .autonomy/evidence/MG-362/red-phase.log
- [X] T008 [US1] Implement roleResultSchema (closed objects, bounds: summary <= 2000 bytes, findings <= 64 with message 1..500, pitch 0..127, velocity 1..127, duration >= 1, start >= 0) in src/orchestration/result_ingestion.cpp
- [X] T009 [US1] Implement NotePatch parsing, canonical JSON (modify sorted by id, remove ascending) and SHA-256 result hash in src/orchestration/result_ingestion.cpp
- [X] T010 [US1] Implement semantic checks (ranges, tracks, ids, duplicates, scope spans before and after, whole-song limit totalBars + 16), patch application with allocateId, coordinator footprintBetween scope check, lockViolations in src/orchestration/result_ingestion.cpp
- [X] T011 [US1] Implement ingestRoleResult layering (ai::isolateResponse -> parseStructuredReply/validateJsonSchema -> ingestRoleResultJson) and roleResultValidator in src/orchestration/result_ingestion.cpp

## Phase 4: User Story 2 - Tool calls and results held to the same standard (P1)

**Goal**: tool runs verified; staged proposals stay staged. **Independent test**: scripted mock tool loop with the MG-361 bridge.

- [X] T012 [P] [US2] Add tool-run tests to tests/unit/test_result_ingestion.cpp: unoffered call, schema-invalid input, injection in a tool result, staged candidate on main, wrong hash, other base, lock-breaking candidate (quarantines the run and withholds every candidate), valid candidate staged with derived patch and hash; branch heads unchanged
- [X] T013 [P] [US2] Write tests/unit/test_mcp_role_ingestion.cpp: ScriptedModelProvider (mock) drives the MG-361 role tools; one valid song.propose staged; a second run proposing a locked-note change quarantined; mainChanged quarantines
- [X] T014 [US2] Implement patchBetween and ingestToolRun (isolation for calls/results with the offered tools as allowlist, ws::loadStoredCandidate, draft-branch, first-parent and base-token checks, same semantics) in src/orchestration/result_ingestion.cpp
- [X] T015 [US2] Implement the adapter ingestRoleToolRun in include/midigenesis/mcp/role_ingestion.h and src/mcp/role_ingestion.cpp

## Phase 5: User Story 3 - Quarantine or summarize, never execute (P2)

- [X] T016 [P] [US3] Add tests to tests/unit/test_result_ingestion.cpp: findings-only reply summarized with cleaned bounded findings; recordIngestion and recordToolRun append one `task.result` event whose payload contains no fixture marker text and no summary; branch heads unchanged
- [X] T017 [US3] Implement findings cleaning, summary cleaning, recordIngestion and recordToolRun (event payload <= 16 KiB, schema `mg.task.result/1`) in src/orchestration/result_ingestion.cpp

## Phase 6: Polish

- [X] T018 [P] Research note docs/round3/research/mg-362-structured-result-ingestion.md; sources S630, S631 in docs/research/sources.json and docs/research/source-register.md; research-review inventory rows; run scripts/research_check.py and scripts/research_review_check.py
- [X] T019 Build Release (-j 16) and the Qt-free core preset; run targeted tests; save logs under .autonomy/evidence/MG-362/
- [X] T020 Commit implementation and evidence (no attribution trailers)

## Dependencies

T001 -> T002 -> T003 -> US1 (T004..T011) -> US2 (T012..T015) -> US3 (T016..T017) -> T018..T020. Within a story the [P] test tasks can be written in parallel; implementation is sequential in one source file.

## Implementation strategy

MVP = US1 (single structured answer). US2 adds tool runs, US3 recording. Each story's tests stay green before the next.

## Phase 7: Convergence

- [X] T021 Derive the ingestion scope from an MG-360 task assignment (ingestScopeOf) in include/midigenesis/orchestration/result_ingestion.h with a test in tests/unit/test_result_ingestion.cpp, per plan: IngestScope from the task scope (partial)
- [X] T022 Refuse to record an outcome for a task that has no durable task row (MG-359 rows now on main), as recordTaskContext does, in src/orchestration/result_ingestion.cpp with the recording test using a real session task, per FR-012 (partial)
