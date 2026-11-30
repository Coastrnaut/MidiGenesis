# Tasks: MG-185 Workspace sessions

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/workspace.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Register CTest `mcp.stdio_bad_root` (`midigenesis_mcp --root <missing dir>` → exit 2, empty stdout, stderr message) in tests/CMakeLists.txt; new sources are picked up by the `mg_mcp` glob in src/CMakeLists.txt (FR-001, FR-009)

## Phase 2: Foundational

- [X] T002 Declare `WorkspaceLimits` (8 sessions, 16 open projects, 32 candidates, 500 listed, depth 4, 1 MiB, 200000 notes), `WorkspaceConfig`, `ProjectEntry`, `OpenProject`, `Candidate`, `Session`, `WorkspaceSessions`, `registerWorkspaceTools` in include/midigenesis/mcp/workspace.h with stub src/mcp/workspace.cpp and src/mcp/workspace_tools.cpp (FR-001..FR-009)
- [X] T003 Write failing tests tests/unit/test_mcp_workspace.cpp with a temporary-directory fixture (roots `SongsA` with `a.mgl`, `sub/b.mgl`, `broken.mgl`, `notes.txt`, a 5-level-deep project; `SongsB/c.mgl`; `Private/secret.mgl` outside): root validation, opaque ids `^p_[0-9a-f]{32}$` and relative names, ≥ 10 path-like id attempts refused at `/project_id`, no absolute path in any output, revisions `^r1-[0-9a-f]{64}$`, candidates (create, chain, list, discard; file content and count unchanged), locked chord and stale revision refused, cross-session isolation (open/create/chain/discard/list after close), limits, server wiring; MG-185 step in tests/core_standalone/mcp_check.cpp; record the red log in .autonomy/evidence/MG-185/red-phase-build.log (FR-001..FR-009, SC-001..SC-004)

## Phase 3: User Story 1 - Projects without exposing the disk (P1)

- [X] T004 [US1] Implement root validation (absolute, existing directory, not UNC, not a drive root, canonical, de-duplicated), id minting (`std::random_device`, 128 bits), listing (`*.mgl`, depth ≤ 4, no links, canonical containment, per-session stable ids, ≤ 500, sorted) and read-only open (containment re-check, ≤ 1 MiB, `parseAny` + `compile`, `revisionOf`) in src/mcp/workspace.cpp (FR-001..FR-005)
- [X] T005 [US1] Implement `workspace.open_session|close_session|list_projects|open_project` in src/mcp/workspace_tools.cpp with id-pattern schemas and root-relative output only; register them in `builtinRegistry()` (src/mcp/tool_registry.cpp) (FR-002, FR-004, FR-009)
- [X] T006 [US1] Parse repeatable `--root DIR` in src/mcp/main.cpp, create `WorkspaceSessions` and pass it to the server; invalid roots → stderr message, exit 2 (FR-001, FR-009)

## Phase 4: User Story 2 - Temporary candidates (P1)

- [X] T007 [US2] Implement `createCandidate` (copy of open project or same-project candidate, `mgl::applyTransaction`, typed refusal with the transaction's first error) and `discardCandidate` in src/mcp/workspace.cpp, and tools `candidate.create|list|discard` in src/mcp/workspace_tools.cpp (FR-006, FR-008)

## Phase 5: User Story 3 - Session isolation (P1)

- [X] T008 [US3] Ensure every lookup is per session (unknown ids in another session → `mcp.workspace.unknown_*`), closing drops all state, limits enforced, in src/mcp/workspace.cpp (FR-007, FR-008)

## Phase 6: Polish

- [X] T009 Regenerate and review the tools/list golden lines in tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl (workspace tools added; nothing else may change) (SC-004)
- [X] T010 [P] Document workspace sessions (roots, ids, tools, limits, isolation) in docs/mcp/protocol.md (FR-009)
- [X] T011 [P] Mark threat T04's MG-185 mitigation implemented in docs/security/threat-register.json citing `test_mcp_workspace::noAbsolutePathAccess`, `test_mcp_workspace::crossSessionIsolation`, `test_mcp_workspace::rootsValidated`; keep MG-196 planned; regenerate docs/security/threat-model.md; `python -I scripts/threat_check.py` clean (FR-002, FR-007)
- [X] T012 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-185/ (SC-004)

## Dependencies

T001 → T002 → T003 (red) → T004 → T005 → T006 → T007 → T008 → T009 → T010/T011 → T012.

## Parallel Examples

T010 and T011 in parallel after T009.

## Implementation Strategy

MVP = US1 + US3 (no path access, isolation = acceptance); US2 adds candidate storage on the same session model.

## Phase 7: Convergence

- [X] T013 Add test cases for an oversized (> 1 MiB) project refused with `mcp.workspace.too_large` and for a workspace without roots (sessions open, empty listing) in tests/unit/test_mcp_workspace.cpp per Spec Edge Cases (partial)
- [X] T014 Add a listing-cap case (`maxListedProjects` = 2 with 4 projects → 2 entries and `truncated: true`) in tests/unit/test_mcp_workspace.cpp, and note in docs/mcp/protocol.md that lock refusal is exercised with a score-level track lock per FR-006/FR-008 (partial)
