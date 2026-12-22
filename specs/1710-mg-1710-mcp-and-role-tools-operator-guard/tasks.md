# Tasks: MG-1710 MCP and role tools, operator: guard

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/launch.md](contracts/launch.md)
**Tests**: requested by the acceptance (two named CTest tests).

## Phase 1: Setup

- [X] T001 Keep specs/1710-mg-1710-mcp-and-role-tools-operator-guard/RESUME.md current

## Phase 2: User Story 1 - lint never calls a broken plan fine (P1)

**Independent test**: backlog.cap_0255.ac02_mgl_lint_invalid_plan_not_ok.

- [X] T002 [US1] Qt-free check tests/core_standalone/mgl_lint_invalid_check.cpp: through `mcp::builtinRegistry().call("mgl.lint", ...)`, an unreadable plan gives ok false, parseOk false, errors >= 1, findings with rule and line; a plan with two themes of one name gives ok false, errors >= 1, a finding with its rule; a valid plan gives ok true, errors 0
- [X] T003 [US1] Register backlog.cap_0255.ac02_mgl_lint_invalid_plan_not_ok in tests/mcp/CMakeLists.txt

## Phase 3: User Story 2 - a merge grant names a real branch (P1)

**Independent test**: backlog.cap_0255.ac03_grant_refuses_missing_or_pathlike_branch.

- [X] T004 [US2] Path-like refusal ("empty, . or .. segment, or a leading or trailing /", exit 2) while parsing --grant-merge in src/cli_ws/mcp_main.cpp
- [X] T005 [US2] Existence refusal after the workspace opens (no branch, or archived; exit 2; nothing on stdout) in src/cli_ws/mcp_main.cpp
- [X] T006 [US2] Qt test tests/mcp/grant_merge_branch_test.cpp: fresh workspace with main; `nope`, `../main`, `/main`, `main/`, `a//b`, `./x` exit 2 with the contract messages and empty stdout; `main` with input closed exits 0
- [X] T007 [US2] Register backlog.cap_0255.ac03_grant_refuses_missing_or_pathlike_branch in tests/mcp/CMakeLists.txt (Qt builds only)

## Phase 4: Polish

- [X] T008 Core-step rows if dropped in tests/governance/gate_core_step/core-step-dropped-tests.tsv; honesty entries if needed
- [X] T009 Build and run both tests plus the mcp suite through the tokens

## Dependencies

T004 before T005 before T006; T002 and T006 independent. Parallel: US1 and US2.
