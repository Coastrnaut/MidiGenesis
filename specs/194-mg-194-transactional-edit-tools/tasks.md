# Tasks: MG-194 Transactional edit tools

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/edit-tools.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Declare `registerEditTools(ToolRegistry&)` in include/midigenesis/mcp/music_tools.h with a stub in src/mcp/edit_tools.cpp registered from `builtinRegistry()` in src/mcp/tool_registry.cpp (FR-007)

## Phase 2: Foundational

- [X] T002 Write failing tests tests/unit/test_mcp_edit.cpp: tools registered with classes/capabilities from the contract; atomic apply (two-op patch with second op on unknown track, locked track, full storage, malformed patch: session snapshot of candidate ids + revisions + open project revision identical before/after); stale base revision -> `mcp.edit.stale_revision` with nothing stored; preview revision == apply revision and preview stores nothing; undo chain (two chained applies, undo returns parent candidate revision then project revision; wrong `expected_revision` -> `mcp.edit.stale_revision`; descendants -> `mcp.edit.has_descendants`); compare equals `mgl::diffProjects` and self-compare identical; compare across projects -> `mcp.edit.project_mismatch`; `project_changed` false; MG-194 step in tests/core_standalone/mcp_check.cpp; red log .autonomy/evidence/MG-194/red-phase-build.log (SC-001..SC-004)
- [X] T003 Extend `Candidate` with `parentCandidateId` and `transactionJson` and add `WorkspaceSessions::undoCandidate(sessionId, candidateId, expectedRevision)` (stale / descendants / unknown refusals, removes only on success) in include/midigenesis/mcp/workspace.h and src/mcp/workspace.cpp; `createCandidate` records parent ("" for the project) and compact `transactionToJson(tx)` (FR-002, FR-005)

## Phase 3: User Story 1 - Atomic apply (P1)

- [X] T004 [US1] Implement `edit.apply` (candidate_write; `candidate.write`, `score.read`; inputs session_id, project_id, candidate_id?, patch 2..262144 chars; output candidate_id, parent_candidate_id, base_revision, revision, summary, `project_changed: false`, approval text) via `createCandidate`; map `mgl.tx.stale_revision` to `mcp.edit.stale_revision`, other engine errors to `mcp.edit.refused`, parse errors to `mcp.edit.bad_patch` in src/mcp/edit_tools.cpp (FR-002, FR-003, FR-004)

## Phase 4: User Story 2 - Preview (P1)

- [X] T005 [US2] Implement `edit.preview` (read_only; `score.read`) running `mgl::applyTransaction` on a copy of the resolved target; `ok`, `base_revision`, `revision`, `refusal {code, message, op}` and summary; unknown ids and malformed patches are tool errors in src/mcp/edit_tools.cpp (FR-001)

## Phase 5: User Story 3 - Undo (P2)

- [X] T006 [US3] Implement `edit.undo` (candidate_write; `candidate.write`; session_id, candidate_id, expected_revision) returning `undone_candidate_id`, `restored {candidate_id, revision}`, `project_changed: false` in src/mcp/edit_tools.cpp (FR-005)

## Phase 6: User Story 4 - Compare (P2)

- [X] T007 [US4] Implement `edit.compare` (read_only; `score.read`; session_id, project_id, from_candidate_id?, to_candidate_id?) with id lists capped at 256 each, plan paths at 100, `truncated`, `identical` in src/mcp/edit_tools.cpp (FR-006)

## Phase 7: Polish

- [X] T008 Regenerate and review tools/list golden lines in tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl (edit tools added only; existing entries byte-identical)
- [X] T009 [P] Document transactional edit tools in docs/mcp/protocol.md and mark the T06 MG-194 mitigation implemented with CTest citations in docs/security/threat-register.json; run `python scripts/threat_check.py --write`
- [X] T010 Build Debug/Release, Release CTest `mcp|export`, core-only preset; save .autonomy/evidence/MG-194/feature-check.log (SC-004)

## Dependencies

T001 -> T002 (red) -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010. US1 is the MVP; US2..US4 depend on T003 only.

## Parallel Opportunities

T009 docs can run alongside T008. All tool handlers share one source file, so implementation is sequential.

## Implementation Strategy

MVP = US1 (atomic apply with stale refusal); then preview, undo, compare.

## Phase 8: Convergence

- [X] T011 Test that a patch with zero operations and one with 257 operations are refused by edit.apply with `mcp.edit.bad_patch` and leave the session unchanged in tests/unit/test_mcp_edit.cpp per Spec Edge Cases (partial)
- [X] T012 Test that edit.compare caps note id lists at 256 and sets `truncated` for a candidate that modifies more than 256 notes (long plan, transpose) in tests/unit/test_mcp_edit.cpp per FR-006 (partial)
