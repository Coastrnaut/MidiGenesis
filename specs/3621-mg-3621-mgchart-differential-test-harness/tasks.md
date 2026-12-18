# Tasks: MG-3621 · F14 Differential test harness

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/failure-record.md
**Tests**: the harness is the test (core.differential_harness).
T001-T016 were built and gated in 20261217T051341Z and are verified against the code; T017-T018 add the record round
trip of the 2026-12-17 clarification.

## Phase 1: Setup

- [X] T001 Register diff_native_check in mg_core_tests and core.differential_harness (WIN32, MG_EXPERIMENT_PYTHON, `python -I -B`, seed 3621, 900 s, pass "differential_test: OK") in tests/mgl/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Native leg: one line per file with `checkJson(checkChart(bytes, dialect))`, reads only, in tests/mgl/diff_native_check.cpp
- [X] T003 Seeded case generator over funk-002 and industrial-035 with the 13 mutation kinds (`cases`, `mutate`) in scripts/experiments/review/tests/differential_test.py

## Phase 3: User Story 1 - the three contracts agree (P1)

**Independent Test**: log line `contracts: 50 cases, N through stdio, 0 new mismatches`.

- [X] T004 [US1] Native, CLI (`studio chart check --json`), modern stdio and legacy stdio legs compared in canonical form; error forms never agree (`legs`, `agree`) in scripts/experiments/review/tests/differential_test.py
- [X] T005 [US1] Stdio legs only for valid UTF-8 up to 256 KiB (`representable`) in scripts/experiments/review/tests/differential_test.py
- [X] T006 [US1] Minimize (line chunks then byte halving, budget 60) and record with schema mg.differential.failure/1, seed, pin, per-leg hashes and input (`minimize`, `pin`, `record`) in scripts/experiments/review/tests/differential_test.py
- [X] T007 [US1] Replay committed records from tests/fixtures/differential/failures at start and `--replay FILE` alone, checking the input hash (`replay`, `main`) in scripts/experiments/review/tests/differential_test.py
- [X] T017 [US1] Every run records the original funk case into the temporary folder, replays it and requires "does not reproduce" with the same seed (FR-005) in scripts/experiments/review/tests/differential_test.py (2026-12-17, slot-5 on feat/quick-nine at proto d61fa0ca5, Release Ninja build: already in differential_test.py (record round trip, lines 572-575); verified by the run below)

## Phase 4: User Story 2 - exports never corrupt the previous output (P1)

- [X] T008 [US2] Repeated exports identical MThd files; refusal leaves the sentinel; no stray files (`export_leg`) in scripts/experiments/review/tests/differential_test.py
- [X] T009 [US2] Read-only, folder and missing-parent targets refused with the sentinel intact; six kills leave previous or complete bytes, in scripts/experiments/review/tests/differential_test.py

## Phase 5: User Story 3 - failed titles never advance (P1)

- [X] T010 [US3] Faults at calls 1..7 of atomic, replace (access failure) and copyfileobj keep the pointer (`store_cases`) in scripts/experiments/review/tests/differential_test.py
- [X] T011 [US3] Cancellation at checks 1..3, truncated pointer refused, in scripts/experiments/review/tests/differential_test.py
- [X] T012 [US3] Two writers on one title (stale parent, moved parent between check and switch) refused; partial queue with exit-zero caller, in scripts/experiments/review/tests/differential_test.py against scripts/experiments/review/queue_store.py

## Phase 6: User Story 4 - damaged evidence (P2)

- [X] T013 [US4] MeasurementCache repairs damaged entries through a sibling file and os.replace, counts `repaired`, tolerates PermissionError, in scripts/experiments/review/review_evidence.py; four damaged forms checked by `memory_case`
- [X] T014 [US4] `quarantine`/`proven` refuse manifest and pair drift, record once in quarantine.json and keep the files, in scripts/experiments/review/experiment.py; checked by `manifest_case`
- [X] T015 [US4] Missing native context, verified and unverified replies, onset edit and the 058 ceiling (`ceiling_case`); old plan schema and unsupported or missing MCP revisions (`old_client_cases`) in scripts/experiments/review/tests/differential_test.py

## Phase 7: Polish

- [X] T016 Offline and private-data free: only tests/fixtures/chart inputs and synthetic stores in a temporary folder under the test output (FR-011)
- [X] T018 Build mg_core_tests, midigenesis, midigenesis_mcp and midigenesis_studio_core (agent-ninja-release, build token, -j 8 below normal) and run `ctest -R "^core\.differential_harness$"`; record the log lines and run time (SC-005) (2026-12-17, slot-5 on feat/quick-nine at proto d61fa0ca5, Release Ninja build: core.differential_harness passed in 21.3 s)

## Dependencies

T001-T003 first; US1..US4 share one file and are verified in order; T017 after T006-T007; T018 last.

## Parallel opportunities

T013 and T014 (different modules) can be verified in parallel with the US1 tasks.

## Implementation strategy

Verify the gated harness, add the round trip, build the four executables and run the harness once.

## Phase 8: Convergence
Converge 2026-12-17 (time-boxed: the lead ordered the gate started; no further builds). Open items:
- [X] T019 Run core.differential_harness once with the record round trip added (T017 written, unrun) and record the log lines and run time per FR-005, SC-001, SC-005 (partial) (2026-12-17, slot-5 on feat/quick-nine at proto d61fa0ca5, Release Ninja build: core.differential_harness passed in 21.3 s with the record round trip)
