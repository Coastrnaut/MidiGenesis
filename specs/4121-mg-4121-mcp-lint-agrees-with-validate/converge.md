# Outside converge: MG-4121

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome converged (gaps 0)

Entry chains:
- L (MCP tool `mgl.lint` / `mgl.validate`, both servers): src/mcp/tool_registry.cpp:433 `registerMglTools` -> src/mcp/tools/mgl_tools.cpp:714, `mgl.lint` handler `runLint` (:732-743) -> :149 -> one `mgl::checkPlan(source)` :191, added error findings :196-221, `ok`/`errors` :223-225; `mgl.validate` `runValidate` uses the same `checkPlan` :120.
- G (launch `midigenesis_ws_mcp --grant-merge BRANCH`): src/cli_ws/mcp_main.cpp:141-146 (second option -> exit 2 while reading arguments, before opening), :241-249 (missing or archived branch -> "--grant-merge: no branch 'NAME' in this workspace", exit 2, before serving).

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | L: mgl_tools.cpp:196-221 (errors only; dedupe on code, line, column; rule = code; empty track/section/theme; after lint's findings) | mcp.mg4121_lint_validate.named; tier_gate; Passed | finding fields; checked (each validate error once) | no |
| FR-002 | L: :223-225 | mcp.mg4121_lint_validate.named, mcp.mg4121_lint_validate.fixtures (0 of N lint-ok); backlog.cap_0255.ac02_mgl_lint_invalid_plan_not_ok; tier_gate; Passed | - | no |
| FR-003 | L: for an accepted plan `added` is empty; flags from `check.flags` :192 | mcp.mg4121_lint_validate.valid (field for field against the copied old handler, incl. engine-stage-only plan); core.mgl_lint, test_mcp_registry, core.round5_journeys, core.mgl_lint_engine_preconditions; tier_gate; Passed | - | no |
| FR-004 | G: mcp_main.cpp:241-249 | backlog.cap_0255.ac03_grant_refuses_missing_or_pathlike_branch (grant_merge_branch_test archivedBranchRefused, control start first); tier_gate; Passed | "--grant-merge: no branch 'old' in this workspace"; checked, stdout empty checked | no |
| FR-005 | G: mcp_main.cpp:141-146 | backlog.cap_0255.ac03_grant_refuses_missing_or_pathlike_branch (grantGivenTwice, 2 rows); Passed | "--grant-merge given more than once"; checked; usage text :57-64 not checked | no |
| FR-006 | L: schema and description unchanged | governance.r6_mcp_interop_structural; governance,r6,tier_fast,tier_gate; Passed (catalogue hash) | - | no |
| SC-001 | as FR-001/002 (3 planted plans; planted old handler ok on 3 of 3) | mcp.mg4121_lint_validate.named; Passed | - | no |
| SC-002 | as FR-002 | mcp.mg4121_lint_validate.fixtures; Passed | N printed | no |
| SC-003 | as FR-003 | mcp.mg4121_lint_validate.valid; Passed | - | no |
| SC-004 | G | backlog.cap_0255.ac03_grant_refuses_missing_or_pathlike_branch; Passed | - | no |

## Gaps

None. The author's open T012 is now covered: every named and neighbouring test passed in gate 2 at fc642405e1.

Observation (not a gap): the dedupe at mgl_tools.cpp:200-201 matches an existing lint finding of any severity; if a
lint warning ever shared a validate error's code, line and column, the validate error would not be added and `ok`
could stay true. Lint rule codes (`lint.*`) and validate codes (`mgl.*`) do not overlap today.

## Earlier converge (author's, kept)

# Convergence: MG-4121 (by reading; not built; T012 waits for the shared build)

Written by hand. C = tests/core_standalone/mgl_lint_validate_check.cpp, G = tests/mcp/grant_merge_branch_test.cpp,
T = src/mcp/tools/mgl_tools.cpp, M = src/cli_ws/mcp_main.cpp.

**Fault seen on the gated build.** I made one run of the gated `midigenesis_mcp` (studio-fb5dd0b012), with input and
output in my scratch folder. For the three named plans, `mgl.validate` refused each one: `mgl.sem.unknown_engine` line 11,
`mgl.sem.unknown_reference` line 10, `mgl.sem.unknown_scale` line 5. `mgl.lint` answered `ok: true` with 0 errors for all
three. The same run showed two more answers. The engine-stage plan already lints not ok (`mgl.compile.engine_failed`, line 9).
tests/fixtures/mgl/lint/p0/r0_01_ignition.mgl validates ok, so the registry test that compares lint findings with the
core lint is not touched.

| Item | Code | Assertion |
|---|---|---|
| FR-001 validate errors as findings, once | T:186-226 (one `checkPlan`, error diagnostics not matching an existing finding on rule, line, column) | C named :129, missingFindings :109 (exactly one finding each) |
| FR-002 not ok, counted | T: `ok` = lint ok and no added error; `errors` + added | C named; C fixtures :152 (0 of N lint ok) |
| FR-003 valid plans unchanged | T: no errors added for an accepted plan; flags from the same engine stage | C valid :180 (field for field against todaysLint :64) |
| Edge: engine-stage-only plan as before | T: the engine errors now come from the plan check | C valid :201 |
| Edge: bound kept | T: stops adding at kMaxLintFindings + 1; `errors` counts all | reading only (no fixture has over 100 errors) |
| FR-004 archived branch | M:191-198 (unchanged) | G archivedBranchRefused :140 (control start, then exit 2, message, empty output) |
| FR-005 option twice | M:122-126 | G grantGivenTwice :158 (2 rows) |
| FR-006 schema unchanged | T: schema and description untouched | T012: tools.catalog.txt hash check unchanged |
| AC-1 [planted: today's handler] | todaysLint :64 | C :144 (ok for 3 of 3) |
| AC-2 | fixtures | C :174 (today's handler ok on >= 1 refused fixture) |
| AC-3 | valid | C :207 (planted extra finding seen) |
| AC-4 | G | control launch before the archived mark |

Open points:
- Gate 1 (336579c95f, 4,764 of 4,764 passed) has since run the named tests of this feature, all green (ticks in tasks.md); what is still open stands open in tasks.md with its reason.
- Other tests that call `mgl.lint` and should not change, to run with the build:
  - test_mcp_registry (the ignition plan validates, see above);
  - round5_journeys (oracle mcp_agent_song: the draft plan's error rules are ["lint.range.role_gate"]; this holds if the draft validates);
  - plan_honesty (flags);
  - engine_preconditions and lint_engine_preconditions (engine_failed is kept once);
  - the MCP fuzz fixture (size refusal unchanged).
- The tool's output schema still describes `ok` as "the plan parsed and lint found no errors". This is still true, because
  validate's errors are now lint errors. It is left unchanged so the catalogue hash stays.
- Outcome: converged by reading; no convergence tasks appended. T012 stays open.
