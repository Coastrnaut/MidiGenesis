# Tasks: Repo check for CLI auth (MG-1223)

**Input**: spec.md, plan.md, contracts/cli-auth.md, research.md
**Tests**: requested (SC-001..SC-003): planted self-test cases plus the real-tree run.

## Phase 1: Setup

- [X] T001 Create tools/repo_check/checks/cli_auth.cpp with `MG_REPO_CHECK(cli_auth, "cli-auth", ...)` (globbed by tools/repo_check/CMakeLists.txt; no list edited)

## Phase 2: Foundational

- [X] T002 Scope filter `inScope(path)` per FR-001 ("file name contains `claude_cli`, `cli_bridge`, `cli_lane`, `cli-lane`, `lane_switch`, or a `cli_bridge/` folder; minus `tools/repo_check/` and `tests/repo_check/`") and line helpers (comment skip, marker with reason) in tools/repo_check/checks/cli_auth.cpp

## Phase 3: User Story 1 - forbidden lines fail (P1, MVP)

- [X] T003 [US1] Rules `bare_passed` (C++ literal `"--bare"`/`"--bare=` plus a build call; shell word `--bare`) and `api_key_read` (key name plus a read/copy call; shell `$`, `export `, `=`) in `scanText(path, text)` in tools/repo_check/checks/cli_auth.cpp
- [X] T004 [US1] `run`: scan `listFiles` in scope, print `DEFECT <file>:<line> <rule>: <hint>` and `cli-auth: OK files=N`, exit 1/0
- [X] T005 [US1] Self-test cases: planted `--bare` push_back, getenv of ANTHROPIC_API_KEY, env insert of ANTHROPIC_AUTH_TOKEN, shell `--bare` and shell `$ANTHROPIC_API_KEY` each fail; full-tree run on a TempTree with and without them

## Phase 4: User Story 2 - safety code passes (P1)

- [X] T006 [US2] Self-test cases from group A's shapes: `v.find("--bare")`, `{"--bare", CliFlagClass::Forbidden, ...}`, `refuse(..., "--bare is never passed")`, `// never --bare`, the `isApiKeyVariable` name list, `--bare-metal`, a marked line; each gives 0 defects; a marker without reason gives `allow_without_reason`

## Phase 5: User Story 3 - credential files (P2)

- [X] T007 [US3] Rule `credential_file` (`.credentials.json`) and its self-test case

## Phase 6: Polish

- [X] T008 Register tests/repo_check/batches/r8-mg1223.cmake: `governance.r8_cli_auth_selftest` (`--self-test`, pass "cli-auth self-test: OK") and `governance.r8_cli_auth` (pass "cli-auth: OK"), label governance
- [X] T009 Build mg_repo_check (build token, -j 8) and run `ctest -R "^governance\.r8_cli_auth"`
- [ ] T010 Test-audit rows and governance/docs run at the group end

## Dependencies

T001 -> T002 -> T003 -> T004; T005..T007 after T003; T008 after T004.

## Strategy

MVP = US1 + US2 together (a check that flags safety code is unusable).
