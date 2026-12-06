---
description: "Task list for MG-779 E15 canary egress test"
---

# Tasks: E15 canary egress test

**Input**: specs/779-mg-779-e15-canary-egress-test/ (plan.md, spec.md, research.md, data-model.md,
contracts/e15-result.md, quickstart.md)
**Tests**: requested (test-first): `research.r6_e15`.
**Experiment order**: freeze check of E15 (runner), dry run on a planted root now, registered run on the evidence build
after MG-769 (T010).

## Phase 1: Setup

- [X] T001 Register `research.r6_e15` (TIMEOUT 300, PASS_REGULAR_EXPRESSION "r6_e15: OK", LABELS research, bins `--midigenesis`, `--studio-core`) in tests/r6/experiments.cmake

## Phase 2: User Story 2 - The poller sees endpoints (P1, foundational for US1)

**Independent test**: `research.r6_e15` (poller part).

- [X] T002 [US2] Write the poller part of tests/r6/e15/test_e15.py (failing first): a planted `python -I` child binds a listening TCP socket and a UDP socket on 127.0.0.1 and lives 2 s; `run_experiment.poll_process` (interval 100 ms) records both local ports with the child's pid, `samples` >= 5 and achieved interval under 200 ms; `Get-NetTCPConnection`/`Get-NetUDPEndpoint -OwningProcess <pid>` (one PowerShell call) list the same ports; a child that opens nothing gives 0 endpoints
- [X] T003 [US2] Implement the poller in scripts/experiments/run_experiment.py: `endpoint_rows()` over GetExtendedTcpTable (TCP_TABLE_OWNER_PID_ALL, AF_INET and AF_INET6) and GetExtendedUdpTable (UDP_TABLE_OWNER_PID) via ctypes, `poll_process(cmd, data, timeout, env)` (Popen, sample at start then every POLL_INTERVAL_MS = 100 until exit, return code, stdout, endpoints, poll block), and `ctx.studio(..., poll=False)` that uses it and adds `endpoints` and `poll` to the attempt record only when polled

## Phase 3: User Story 1 - Offline runs own no endpoint and leak no canary (P1)

**Independent test**: `research.r6_e15`.

- [X] T004 [US1] Write the analysis part of tests/r6/e15/test_e15.py (failing first): canaries are unique per unit and derived from seed and unit; AC1 a simulated studio CLI with no endpoints gives support only when arms B and C are observable; AC2 a planted endpoint in one unit and a canary in an undeclared mock category are each named and give contrary (also with other units unobserved); a canary in the envelope counts under transcript_content, not egress; unreported categories give `unobservable:payload_categories`; AC3 the real entry on a planted root (tests/r6/runner/entry_plant.py, with tests/fixtures/r6/main) and the slot binaries gives not_estimable with 48 coverage rows (24 flow, 24 mock), arm A measured with 0 endpoints, every call in attempts.jsonl polled; result.json holds no brief or song text
- [X] T005 [US1] Implement scripts/experiments/e15/analysis.py: `canary(seed, unit)`, canary song and brief copies under ctx.out_dir/canary, catalog discovery of arms A/B/C, `ctx.studio(..., poll=True)` for every call, unit classification, outcome per FR-004, secondaries (poll block, network counters from envelope keys when present, payload categories, transcript content), exclusions for crash/timeout; the polling method note through `ctx.log` (deviations.md, plan: Design)

## Phase 4: User Story 3 - Mock runs send only declared categories (P2)

- [X] T006 [US3] Cover arm C in T004/T005: categories from envelope keys `payload_categories`/`declared_categories`, egress = canary in an undeclared category

## Phase 5: Polish

- [X] T007 [P] Add the e15 row and the poller note to scripts/experiments/README.md
- [X] T008 Dry run on this checkout `python -I scripts/experiments/run_experiment.py E15 --dev-bin build/windows-msvc-ninja/Release` (out/r6-dry, never of record); record the outcome in the dev evidence
- [X] T009 Reconfigure, build and run `ctest -R "^research\.r6_e15$"` plus governance.r6_runner (the runner change) through the build token; dev evidence .autonomy/evidence/MG-779/dev/
- [ ] T010 After MG-769 (not in this pre-build): registered run `--bin-root {main}/out/r6-evidence/<commit>` and result docs/lab/engineering/rounds/round6/results/E-15/result.md

## Dependencies

T001 -> US2 (T002 -> T003) -> US1 (T004 -> T005) -> T006 -> T007..T009; T010 waits on MG-769.
Parallel: T007 with T008.

## Implementation strategy

MVP is the poller self-test (US2), then the dry run (US1); arm C is exercised on the simulated CLI now and on the
frozen build in T010.

## Phase 6: Convergence

- [X] T011 Test the unreadable-table edge case: a simulated call whose poll block carries `error` gives status `poller_unavailable` and the outcome `not_estimable`, in tests/r6/e15/test_e15.py per Spec §Edge Cases (missing)
- [X] T012 State the bound-only TCP socket limit (the owner-pid table lists listening and connecting sockets, not sockets that are only bound) in research.md and plan.md Known issues, and add `ctx.last_poll` to contracts/e15-result.md per plan: Design (partial)
