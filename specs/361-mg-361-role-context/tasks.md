# Tasks: MG-361 Role context

**Input**: The design documents in `specs/361-mg-361-role-context/`.
**Tests**: Requested. The acceptance criteria are exact scope, a minimized payload, stable references, a tool set that is recorded and bounded, and no unsafe tools. Constitution V requires the tests to be written first.

## Phase 1: Setup

- [X] T001 Register the research sources S580..S586 in docs/research/sources.json and docs/research/source-register.md. Add the note docs/round3/research/mg-361-role-context.md. Run `python -I scripts/research_check.py`.
- [X] T002 Register `core.role_tools` (`role_tools_check`, linked to mg_mcp) in tests/CMakeLists.txt.

## Phase 2: Foundational (contracts and red phase)

- [X] T003 Declare include/midigenesis/orchestration/role_tools.h, include/midigenesis/orchestration/role_context.h and include/midigenesis/mcp/role_tools.h, following contracts/role-context.md.
- [X] T004 [P] Write tests/unit/test_role_context.cpp, covering US1 and US4 together with the core tool-set rules.
- [X] T005 [P] Write tests/unit/test_mcp_role_tools.cpp, covering US2 and US3.
- [X] T006 [P] Write tests/core_standalone/role_tools_check.cpp. It must validate all 20 sets against `inAppRegistry()`, build one context, and print `role_tools_check: OK`.
- [X] T006a Build Release and record the expected failure in .autonomy/evidence/MG-361/red-phase-build.log.

## Phase 3: User Story 1 - Exact, bounded context (P1)

- [X] T007 [US1] Test the context builder:
  - The notes for a scope of bars 5..12 on track "Bass" equal an independent filter, with ids and lock flags.
  - A lock outside the scope is present in `summary.locks`.
  - A budget that is too small is refused with `orch.ctx.budget_too_small`.
  - Two builds produce byte-identical output.
  - A title containing a path or key is absent from the text. Path-like text inside the scope fails with `orch.ctx.minimization`.
  - A base revision mismatch fails with `orch.ctx.base`.
  - Task constraints are present.
- [X] T008 [US1] Implement `buildTaskContext` and `buildTaskContextFor` in src/orchestration/role_context.cpp. Reuse `compressContext` and `retrieveNotes` from MG-220 and `promptMinimizationViolation`.

## Phase 4: User Story 2 - Curated safe tool sets (P1)

- [X] T009 [US2] Write the core tests for the tool-set table:
  - All 20 roles are present, each with at most 12 tools.
  - Offline-only roles (reviewer, coordinator, revision_specialist) have empty sets.
  - Propose tools appear only for roles that propose changes.
  - `roleToolSetProblems` reports injected violations.
- [X] T010 [US2] Write the MCP tests:
  - `validateRoleToolSets(inAppRegistry())` is empty.
  - Injected `export.midi`, `workspace.open_session`, `score.notes` (file workspace), `edit.apply` and unknown names are each reported.
  - Every projected schema passes `ai::checkProviderSchema` and has no `session_id`, `project_id`, `path` or `file` property.
  - Each role's projected sum is ≤ 20 tools, ≤ 24 optional parameters and ≤ 16 unions.
  - Provider names are unique.
- [X] T011 [US2] Implement the data table in src/orchestration/role_tools.cpp. Implement classification, projection and validation in src/mcp/role_tools.cpp. Adjust the role sets to the tools that validate. Propose tools also need an explicit allow-list entry (`song.propose`: it writes candidates only to a new draft branch), per analysis U1.

## Phase 5: User Story 3 - Staged proposal only (P1)

- [X] T012 [US3] Write a tool-loop test with `ScriptedModelProvider`, driving a harmony role on an in-memory workspace. The model calls `song_read` (include_score), then `song_propose` with a changed note, then ends its turn. Check:
  - The main token is unchanged.
  - There is exactly 1 staged proposal, whose candidate branch is a draft and is not main.
  - `run.calls` holds both tools in order.

  Then a scripted call to `export_midi` stops the loop with `tool.unknown`, and no handler runs. Finally, the `independent_critic` role is not offered `song_propose`.
- [X] T013 [US3] Implement `buildRoleClientTools`: handlers, staged-proposal capture and the main-unchanged guard.

## Phase 6: User Story 4 - Recording (P2)

- [X] T014 [US4] Test that `recordTaskContext` appends a `task.context` event with the hash, bytes, estimated tokens, base revision, tool-set version and tools. The payload must not contain any note pitch text or the context text. Check that the event survives a reload.
- [X] T015 [US4] Implement `recordTaskContext`.

## Phase 7: Polish

- [X] T016 Build Release (-j 16) and run the targeted ctest: role context, MCP role tools, `core.role_tools`, `test_tool_loop`, `test_mcp_*`, `core.*` and the session suites. Also run the Qt-free core build and `core.role_tools`, plus the research check. Store the logs in .autonomy/evidence/MG-361/.
- [X] T017 Write .autonomy/evidence/MG-361/README.md.

## Dependencies

1. T001 and T002 come first.
2. T003 comes before T004, T005 and T006, which come before T006a.
3. US1 and US2 do not depend on each other.
4. US3 needs US2. US4 needs US1.

## Parallel Example

T004, T005 and T006 can run in parallel, because each works on a different file.

## Strategy

The MVP is US1, US2 and US3, which together give safe tools and a bounded context. US4 adds the record.

## Phase 8: Convergence

- [X] T018 Add a test that changes main between two tool calls and expects mcp.roletools.main_changed, run.mainChanged and no further proposals in tests/unit/test_mcp_role_tools.cpp per FR-008 (partial)
