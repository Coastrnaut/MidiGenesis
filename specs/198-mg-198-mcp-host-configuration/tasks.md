# Tasks: MG-198 MCP host configuration

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/host-config.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create include/midigenesis/mcp/host_config.h (HostKind, HostScope, HostConfigRequest, HostConfigOutput, quoteWindowsArg, hostToolName, readOnlyAllowList, looksLikeBuildTree, renderHostConfig) with stub src/mcp/host_config.cpp and add it to mg_mcp in src/CMakeLists.txt (FR-001, FR-002)

## Phase 2: Foundational

- [X] T002 Write failing tests tests/unit/test_mcp_host_config.cpp: `quoting` (plain, spaces, `&`, `%`, trailing backslash inside quotes, refusal of `"`); `claudeCodeCommand` (hand-written oracle for one request with a spaced root, `--transport stdio`, `--scope`, `--` separator, grants in order); `jsonDocumentsRoundTrip` (mcp-json and Desktop documents parse; command/args equal the request; backslashes escaped); `refusals` (relative exe/root, quote/control characters, unknown grant `shell.exec`/`project.mutate`, bad names `a.b`/empty/65 chars -> mcp.hostconfig.* codes); `hostToolNames` (`workspace.open_session` -> `mcp__midigenesis__workspace_open_session`; allow-list equals the read-only registry tools; every name <= 128 chars); `buildTreeHeuristic`; MG-198 step in tests/core_standalone/mcp_check.cpp; red log .autonomy/evidence/MG-198/red-phase-build.log (SC-001..SC-003)

## Phase 3: User Story 1 - Claude Code (P1)

- [X] T003 [US1] Implement validation, quoting, `claude mcp add` command and `.mcp.json` document, host tool names and allow-list in src/mcp/host_config.cpp (FR-002, FR-003, FR-004, FR-005)

## Phase 4: User Story 2 - Claude Desktop (P1)

- [X] T004 [US2] Implement the Desktop document and notes (file location, restart, logs) in src/mcp/host_config.cpp (FR-001, FR-007)

## Phase 5: User Story 3 - Install outside the build tree (P2)

- [X] T005 [US3] Implement looksLikeBuildTree and the `--print-config HOST [--name] [--exe] [--scope]` option in src/mcp/main.cpp (default exe = running executable, warnings on stderr, refusals exit 2 with empty stdout) (FR-006, FR-008)

## Phase 6: Polish

- [X] T006 Add CTests `mcp.print_config` and `mcp.print_config_refused` in tests/CMakeLists.txt (script tests/cmake/mcp_print_config_test.cmake: exit code, stdout JSON parse, empty stdout on refusal)
- [X] T007 [P] Write docs/mcp/host-configuration.md (verified facts with URLs and access date, install procedure, quoting, allow-list rule, observed vs documented evidence, troubleshooting) and update docs/mcp/protocol.md (link, matrix rows 10-12, registration section) (FR-007, SC-004)
- [X] T008 Build Debug/Release, Release CTest `mcp`, core-only preset; save .autonomy/evidence/MG-198/feature-check.log

## Dependencies

T001 -> T002 (red) -> T003 -> T004 -> T005 -> T006 -> T007 -> T008.

## Parallel opportunities

T007 (docs) can run alongside T003..T006.

## Implementation Strategy

MVP = US1 (Claude Code command and allow-list, the observed host); then Desktop document; then install guidance.

## Phase 7: Convergence

- [X] T009 Add CTest `mcp.print_config_bad_host` (`--print-config vscode` -> exit 2, empty stdout, `mcp.hostconfig.bad_host` on stderr) in tests/CMakeLists.txt per Spec Edge Cases (partial)
