# Tasks: Announced lane backend switch (MG-1220)

**Input**: spec.md, plan.md, contracts/lane-switch.md, data-model.md
**Tests**: requested (SC-001..SC-003), synthetic lanes, `mock: true`.
**Divergence (pipelined)**: MG-1215 (`mg_real_run --backend cli`, group C) is not built; the seam is `rerun_args` in the
attempt-2 specification. No test starts `mg_real_run` or a real CLI.

## Phase 1: Setup

- [X] T001 Create tools/evidence/lane_switch.cpp with `Command laneSwitchAnnounceCommand()` and `Command laneSwitchGuardCommand()` (names `lane-switch announce`, `lane-switch guard`), declare them in tools/evidence/cli_backend.h, add them to `cliBackendCommands()` in tools/evidence/cli_backend.cpp, add the source to tools/evidence/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Lane log reader in tools/evidence/lane_switch.cpp: split lines; parse `word key=value` lines; find the cell's last stop line (`spend_refusal` or `rate_limit` with `cell=<id>`) and whether `protocol_sha256 <hex>` precedes it; protocol `backend_switch: cli` / `backend_switch: cli lanes=A,B` reader

## Phase 3: User Story 1 - announced switch (P1, MVP)

- [X] T003 [US1] `announce`: read cell (`mg.evidence.lane_cell/1`, fields `cell_id`, `row`, `brief_id`, `seed`, `settings`, `order`, `attempt`, `backend` `api`|`cli`, `mock`), run the checks in contract order, then write `<run-dir>/cells/<safe id>/attempt-2.json` (attempt 2, backend cli, `rerun_of_attempt` 1, `attempt1_log` path+sha256, `switch`, `rerun_args` `["--backend","cli","--attempt","2"]`), the marker `backend-switched.txt`, and append the `backend_switch` line
- [X] T004 [P] [US1] Fixtures tests/evidence/cli_backend/fixtures/lane/: protocol-named.txt, protocol-other-lane.txt, protocol-unnamed.txt, cell-api.json, cell-cli.json, cell-bad.json, attempt1.log, lane logs (ok, late-protocol, last-key-no, rate-limit, refusal-then-rate-limit) with `mock` true; logs reference the protocol hash via a `@PROTOCOL_SHA@` placeholder filled by the test
- [X] T005 [US1] Test tests/evidence/cli_backend/switch.cmake: pass case (one log line added, marker, attempt-2 identity fields equal, attempt-1 hash unchanged, rerun_args), registered as `evidence.r8_lane_switch` in tests/evidence/cli_backend/cli_backend.cmake

## Phase 4: User Story 2 - guard (P1)

- [X] T006 [US2] `guard`: explicit start or marker for the lane; readings 0..100 (`lane_switch.usage`); `now - start >= 5` or `now >= 85` -> `lane_switch.weekly_limit`; on pass append `cli_cell_guard`
- [X] T007 [US2] Guard cases in switch.cmake: no marker refused, marker + 40/44 passes and logs both readings, 40/45 and 80/85 refused, explicit start passes

## Phase 5: User Story 3 - unsafe switches refused (P2)

- [X] T008 [US3] Refusal cases in switch.cmake: not_named, other lane, not_in_advance, no_last_key_refusal, rate_limit (alone and after a spend refusal), already_cli, already_switched, attempt1_log_missing, cell; each with exit 7, its code, and the lane log, marker and run folder unchanged

## Phase 6: Polish

- [X] T009 Build mg_evidence (token, -j 8) and run `ctest -R "^evidence\.r8_lane_switch$"`
- [ ] T010 Test-audit rows and governance/docs run at the group end

## Dependencies

T001 -> T002 -> T003 -> T005; T006 after T002; T007/T008 after T003/T006; T004 parallel with T002/T003.

## Strategy

MVP = US1 + US2 (a switch without the guard would let CLI cells run past the weekly stop).
