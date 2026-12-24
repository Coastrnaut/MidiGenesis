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
