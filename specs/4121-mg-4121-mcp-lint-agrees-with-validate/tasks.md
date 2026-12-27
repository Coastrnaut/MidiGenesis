# Tasks: MCP lint agrees with validate; the merge grant is checked once (MG-4121)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lint-answer.md, quickstart.md in this folder.
**Tests**: required by the ledger (each AC on the user's way, with a planted fault).

## Phase 1: Setup

- [X] T001 Register the new check program `mgl_lint_validate_check` (mg_core_tests, links mg_mcp, mg_apply_flags) and tests `mcp.mg4121_lint_validate.{named,fixtures,valid}` with the argument `${CMAKE_SOURCE_DIR}/tests/fixtures/mgl`, PASS_REGULAR_EXPRESSION "mgl_lint_validate_check <case>: OK", TIMEOUT 600, right after `backlog.cap_0255.ac02_mgl_lint_invalid_plan_not_ok` in tests/mcp/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 In tests/core_standalone/mgl_lint_validate_check.cpp write the helpers: call `mgl.lint` and `mgl.validate` through the built-in MCP tool registry (as tests/core_standalone/mgl_lint_invalid_check.cpp does), and `todaysLint(source)`, a copy of the handler's answer before this change (lintPlan with engine cells, the engine stage only when previewCompile is ok and within limits, ok = lint ok and no engine errors), used as the planted fault and the AC-3 reference

## Phase 3: User Story 1 - lint does not pass a plan validate refuses (P1)

**Independent test**: `mcp.mg4121_lint_validate.named`.

- [X] T003 [US1] Case `named` in tests/core_standalone/mgl_lint_validate_check.cpp: three plans built on one valid base (unknown engine `no_such_engine`, a track theme that names no theme, `KEY D_LYDIAN_SHARP9`, an unknown scale). Each must parse (asserted). For each, validate is not ok; lint is `ok: false`, `errors` >= 1, and every validate error has a lint finding with rule = its code, the same line and column, severity "error", and it appears once. Planted: `todaysLint` answers ok true for all three (else the case fails because the fault is not shown)
- [X] T004 [US1] In src/mcp/tools/mgl_tools.cpp `runLint`: replace the previewCompile + runEngineStage block with one `mgl::checkPlan(source)` on the same `source` string; add each of its error diagnostics that no existing finding matches on rule, line and column, as a finding (rule = code, severity, line, column, path, message, hint, empty track/section/theme), after lint's own findings in the check's order; flags from `check.flags`; `ok` = lint ok and no added or engine error; `errors` counts them; the text output lists them as "error CODE: message". The findings stay within today's bound (`boundDiagnostics`, kMaxDiagnostics); the schema is unchanged. Update the comment at the old lines 186-187

## Phase 4: User Story 2 - every invalid fixture (P1)

**Independent test**: `mcp.mg4121_lint_validate.fixtures`.

- [X] T005 [US2] Case `fixtures` in tests/core_standalone/mgl_lint_validate_check.cpp: read tests/fixtures/mgl/invalid/*.json (not expected.json) and the 37 inputs of tests/fixtures/mgl/semantic/cases.json; keep those validate refuses (N, printed, N >= 30); lint is not ok on any of them (0 of N). Planted: `todaysLint` is ok on at least one of the N

## Phase 5: User Story 3 - valid plans as before (P1)

**Independent test**: `mcp.mg4121_lint_validate.valid`.

- [X] T006 [US3] Case `valid` in tests/core_standalone/mgl_lint_validate_check.cpp: for tests/fixtures/mgl/valid/*.json, tests/fixtures/mgl/text/*.mgl and the check's own valid base plan, validate is ok and the lint answer equals `todaysLint`; also one plan that fails only in the engine stage (a bass register under an octave, as in tests/mgl/engine_preconditions_check.cpp) answers as `todaysLint` does (ok, errors, findings) field for field (ok, parseOk, errors, warnings, findings, rulesSkipped, flags; compared as compact JSON). Planted: the same answer with one extra finding added is reported as different

## Phase 6: User Story 4 - the merge grant (P2)

**Independent test**: `backlog.cap_0255.ac03_grant_refuses_missing_or_pathlike_branch`.

- [X] T007 [US4] In src/cli_ws/mcp_main.cpp: a second `--grant-merge` (any name) prints "midigenesis_ws_mcp: --grant-merge given more than once" on stderr and exits 2 while the arguments are read, before the workspace is opened; update the usage text and the MG-1710 comment
- [X] T008 [US4] In tests/mcp/grant_merge_branch_test.cpp: build a branch `old` (createBranch, alternative, from main); `archivedBranchRefused`: launch with `old` starts (control), then mark it archived with one SQL UPDATE on the temporary workspace database (QSqlDatabase QSQLITE, own connection name, closed and removed after), then launch with `old` exits 2, nothing on stdout, stderr has "--grant-merge: no branch 'old' in this workspace"; `grantGivenTwice`: `--grant-merge main --grant-merge main` and `--grant-merge main --grant-merge nope` exit 2 with "given more than once" and nothing on stdout (a launch with `main` alone is the control). Extend the launch helper to take a list of arguments. Update the header comment and the OK line: "grant_merge_branch: OK (1 missing, 1 archived and 5 path-like names refused, the option twice refused 2 of 2, main granted)"
- [X] T009 [US4] Update the PASS_REGULAR_EXPRESSION of `backlog.cap_0255.ac03_grant_refuses_missing_or_pathlike_branch` in tests/mcp/CMakeLists.txt if it names the OK line (else leave it). Done: it names no OK line, left as is

## Phase 7: Polish

- [X] T010 [P] docs/mcp/README.md: `mgl.lint` reports every error `mgl.validate` reports, with its code and line, and is not ok when there is one; docs/architecture/README.md:612 (`--grant-merge BRANCH`): the option may be given once, and an archived branch is refused
- [X] T011 Re-read: no file on the fault brief's do-not-touch list is edited; no new diagnostic code; the lint schema text unchanged
- [X] T012 Build and run (shared build): `ctest -N -R "mg4121|cap_0255|mgl_lint|mcp_mgl|test_mcp_registry"` lists the tests, then run them; also the MCP tool catalogue hash check (tests/fixtures/mcp/interop/tools.catalog.txt), which should not change because the schema and description are unchanged (regenerate it only if the description is edited) -> done: the 18 tests of the regex passed by name (mcp.mg4121_lint_validate.named, .fixtures, .valid, backlog.cap_0255.ac02_mgl_lint_invalid_plan_not_ok, backlog.cap_0255.ac03_grant_refuses_missing_or_pathlike_branch, test_mcp_registry, core.mgl_lint and the cli.mgl_lint cases), and governance.r6_mcp_interop_structural passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)

## Dependencies

- T001, T002 first. T003 -> T004 (the case is written before the fix; it fails on today's handler). T005 and T006 need T004.
- US4 (T007-T009) is independent of US1-US3.
- T012 last.

## Parallel

- T007-T009 beside T003-T006 (different files). T010 beside any.

## Strategy

MVP: US1 (T001-T004). Then US2, US3 (same file), US4, polish, then the shared build.
