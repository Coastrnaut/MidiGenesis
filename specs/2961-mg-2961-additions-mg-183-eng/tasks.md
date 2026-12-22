# Tasks: MCP registration refuses code-execution tools; shipped registries proven clean (MG-2961)

**Input**: Design documents from `specs/2961-mg-2961-additions-mg-183-eng/`

**Tests**: requested (three backlog.mg_2961.ac01_* tests).

## Phase 1: Setup

- [ ] T001 Keep RESUME.md in the spec folder while the id is in progress

## Phase 2: Foundational

- [ ] T002 Declare `bool containsCodeExecutionToken(std::string_view text);` in include/midigenesis/mcp/tool_registry.h beside containsForbiddenToken, and name the new refusal cause in the ToolRegistry::add refusal comment
- [ ] T003 Implement it in src/mcp/tool_registry.cpp with exactly the words eval, script, scripts, code, python, lua, javascript, js, powershell, pwsh, bash, sh, interpreter, repl, wasm (whole segments, lowercase, split on `.`, `_`, `-`, `/`, space); leave containsForbiddenToken unchanged

## Phase 3: User Story 1 - A code-execution tool can never be registered (P1)

**Independent test**: `backlog.mg_2961.ac01_code_tools_refused` passes.

- [ ] T004 [US1] In ToolRegistry::add (src/mcp/tool_registry.cpp) refuse a name matching containsCodeExecutionToken with `mcp.registry.forbidden_name` (after the existing name check) and a capability matching it with `mcp.registry.forbidden_capability` (in the capability loop, before the unknown-capability check)
- [ ] T005 [US1] Write mode `code` of tests/mcp/forbidden_capability_check.cpp: for each of the 15 words register `song.<word>` and a tool with capability `<word>.read`; expect the two codes and size 0; expect `mgl.compile_candidate`, `generator.run`, `harmony.key` not matched; expect `mcp.registry.bad_text` for an 81-byte title and a 1025-byte description; print `forbidden_capability_check: OK code (15 names, 15 capabilities refused; 3 legal names kept; size limits 2/2)`

## Phase 4: User Story 2 - Every shipped registry is clean (P1)

**Independent test**: `backlog.mg_2961.ac01_shipped_registries_clean` passes.

- [ ] T006 [US2] Write mode `shipped`: build builtinRegistry(), builtin + registerSongWorkspaceTools, that + registerSongMergeTools, and inAppRegistry(); a scan function reports each tool whose name or capability matches either predicate, whose name has an `approve`, `lock` or `unlock` segment, or that is song.merge/song.promote outside the grant registry; require 0 findings and both merge tools present in the grant registry; for every role of the orchestration role tool sets require at most 20 tools, each read, analyze or propose; print the OK line of contracts/registry-refusals.md
- [ ] T007 [US2] Register the program (mg_test_program in mg_core_tests, linked to mg_mcp and mg_core) and the three tests in tests/mcp/CMakeLists.txt with their OK lines as PASS_REGULAR_EXPRESSION and TIMEOUT 300

## Phase 5: User Story 3 - The checks catch planted faults (P2)

**Independent test**: `backlog.mg_2961.ac01_planted` passes.

- [ ] T008 [US3] Write mode `planted`: run the scan on a tool list built by hand (not through registration) containing `score.eval`, and on one containing `song.approve`; each must produce exactly one finding; print `forbidden_capability_check: OK planted (2/2 caught)`

## Phase 6: Polish

- [ ] T009 Add the three test names to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted) and an honesty entry in tests/r6/end_user_paths/honesty-reasons.json if governance.r6_test_honesty asks for one
- [ ] T010 Build mg_core_tests and run `^(backlog\.mg_2961\.|test_mcp_registry$|core\.mcp_song_workspace_standalone$|mcp\.r6_promote_merge$|core\.role_toolsets_doc$|governance\.(gate_core_step_dropped_list|r6_test_honesty|interface_index)$)` plus the mcp suite; confirm role-toolsets.md and the MCP export unchanged
- [ ] T011 Delete RESUME.md and commit

## Dependencies

T002 → T003 → T004 → T005; T006 needs T003; T007 after T005/T006/T008; T009 → T010 → T011. T005, T006 and T008 edit one file: sequential.

## Implementation Strategy

MVP is US1 (refusal); US2 and US3 prove the shipped state and the checks.
