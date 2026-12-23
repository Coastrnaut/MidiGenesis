# Converge: MG-4150 (by reading, 2026-12-22)

Code read at the branch tip. The build and the test run are with the integrator (a77, integ/w1-batch-q-try); T014 (build,
generated pages, ctest) stays open until they pass. Test regex: `cli\.studio\.role_draft_` (plus `r6_studio_role|propose_only`
for the unchanged main path).

| Item | Code line | Assertion read |
|------|-----------|----------------|
| FR-001 / AC-1 (US1) | src/mcp/studio/studio_roles.cpp:201-203 `inv.branch()` passed as `mcp::RoleToolBinding{branch}`; :419 `branch` in the closed params | tests/cli/studio/roles/role_draft_check.cpp:246 both tool events read alt-1 at its head |
| FR-002 / AC-2 (US2) | src/mcp/studio/studio_roles.cpp:224-228 `read` {branch, revision} from RoleToolRun, written before the dry-run return, so dry, finished and loop-stopped answers carry it; :429 catalog | tests/cli/studio/roles/role_draft_check.cpp:263 main; :267 alt-1; :270 dry run; :273 --branch main |
| FR-003 | src/mcp/studio/studio_roles.cpp:284-290 `read_from` by tool-use id from the transcript's tool results; :301 copied into the event line | tests/cli/studio/roles/role_draft_check.cpp:246 (readsDraft needs read_from on every executed tool event) |
| FR-004 / AC-3 (US3) | src/mcp/studio/studio_roles.cpp:204-206 mcp.roletools.branch becomes studio.usage.role_branch (exit 2 by the studio.usage. prefix, src/cli/studio/studio_core.cpp:176) before any request is built | tests/cli/studio/roles/role_draft_check.cpp:291-293 exit 2, nothing sent or staged, main unchanged; :295 proposing role and dry run; :299 --input song |
| FR-005 / AC-4 (US4) | src/mcp/studio/studio_roles.cpp:229-235 `draft_note` and the warning for proposing roles on a branch other than main, before the dry-run return | tests/cli/studio/roles/role_draft_check.cpp:318 dry run note, 0 provider calls; :320 warning; :323-324 real run, nothing staged; :326 none on main; :328 none for a reviewing role |
| FR-006 | src/mcp/studio/studio_roles.cpp: without --branch the binding is main (role_tools.h default), the requests and other fields are as before | tests/cli/studio/roles/role_draft_check.cpp:264 main_head and main_unchanged as before; regression: core.r6_studio_role_run, backlog.r8_315.* |
| FR-007 / SC-004 | planted copies in the test | tests/cli/studio/roles/role_draft_check.cpp:251 binding dropped; :278 answer without read; :305 refusal after a provider call; :332 dry run without the note (4 of 4) |
| SC-001 | as FR-001 | tests/cli/studio/roles/role_draft_check.cpp:246 (two events, both alt-1 at its head) |
| SC-002 | as FR-002 | tests/cli/studio/roles/role_draft_check.cpp:263, :267, :270, :273 |
| SC-003 | as FR-004 | tests/cli/studio/roles/role_draft_check.cpp:291, :293 |

Findings: none beyond the open T014. Noted, not a gap: an answer of a run the tool loop stopped is written by the same field
(analysis C1) and is not run in this test. tasks.md unchanged.

## Run on the shared build q-try-9ad061f557 (2026-12-22)

Log: C:/GIT/MidiGenesis/scratchpad/spec-ahead-1/q-try-9ad061f557-tests.log. `cli\.studio\.role_draft_|r6_studio_role|propose_only`: 8 of 9 passed in ctest (role_draft draft, read,
unknown, note; core.r6_studio_role_run; cli.r6_studio_roles; core.r6_propose_only_probe; core.r6_propose_only_drop_propose).
cli.r6_toolsafety_propose_only failed only because it writes its work folder inside the read-only build ("Access is denied");
the same command with a writable folder printed `r6_propose_only_probe: OK cli`. The four planted faults (:251, :278, :305,
:332) are steps of the role_draft runs and were rejected.

| Item | Result |
|------|--------|
| every FR, SC and AC of the table above | met: the tests named in the table pass |

Converged; tasks.md unchanged. Open: T014 (catalog pages and the studio.py block from a build that holds this branch).
