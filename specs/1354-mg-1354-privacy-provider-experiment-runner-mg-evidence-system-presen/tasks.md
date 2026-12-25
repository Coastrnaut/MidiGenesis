# Tasks: Present bench records honestly: unverified endpoint models and replayed cells (MG-1354)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/bench-present.md

**Test regex (targeted run)**: `^(backlog\.cap_0068\.ac0[12]_.*|test_real_validation_bench_replay|test_real_validation_authz|evidence\.r7_skeleton|governance\.(interface_index|r6_test_honesty|cmake_script_policy|r7_evidence_no_qt))$`

Build targets: `mg_evidence`, `test_real_validation_bench_replay`, `test_real_validation_authz`. Spec ahead: a later
build agent implements; nothing here is done yet. No task runs a real bench, mg_real_run against a provider, or any
model call (the Qt test uses the bench's `--mock yes` adapter in process). Qt tests need `QT_QPA_PLATFORM=offscreen`.

## Phase 1: Setup

- [X] T001 (waived by the lead 2026-12-25, reversible: no RESUME.md was written, and no other task needs the file) Write RESUME.md (stage, open tasks) in specs/1354-mg-1354-privacy-provider-experiment-runner-mg-evidence-system-presen/RESUME.md

## Phase 2: Foundational

- [x] T002 Create tools/evidence/bench_present.cpp with a header comment citing MG-1354 and contracts/bench-present.md and `benchPresentCommand()` (name `bench-present`, schema `mg.evidence.bench_present/1`, option `run`); readers: `refusedPath` on the folder first; `result.json` must be a JSON object with `command` "bench" (else 7 `evidence.bench_present.not_bench`), `provider` and `model` text (else 7 `.summary`); `cells.jsonl` LF lines each a JSON object with `arm`, `prompt`, `seed`, `requests`, `usd`, the file ending in a line break (else 7 `.row`, with line number); unreadable → 3 `evidence.io.read` (gate 4c review 2026-12-25: tools/evidence/bench_present.cpp exists (converge.md B:35); backlog.cap_0068.ac01_mark_compatible_endpoint_model_unver and backlog.cap_0068.ac02_mark_replayed_cell_bench_record passed in gate 4c)
- [x] T003 Append `Command benchPresentCommand();  // MG-1354 (bench_present.cpp)` to tools/evidence/commands.h, `all.push_back(benchPresentCommand());` to tools/evidence/commands.cpp and `bench_present.cpp  # MG-1354: bench-present` to the mg_evidence_lib sources in tools/evidence/CMakeLists.txt (shared lists, append only) (gate 4c review 2026-12-25: tools/evidence/commands.h:49, commands.cpp:73, CMakeLists.txt:220)
- [x] T004 Create tests/evidence/bench_present/bench_present.cmake (first line `cmake_minimum_required(VERSION 3.25)`; `-DEXE -DSRC -DWORK -DCASE`; prints `bench present <CASE>: OK` only when every check passed) and register `backlog.cap_0068.ac01_mark_compatible_endpoint_model_unver` (CASE ac01) and `backlog.cap_0068.ac02_mark_replayed_cell_bench_record` (CASE ac02) with LABELS evidence, TIMEOUT 300 and the matching PASS_REGULAR_EXPRESSION in tests/evidence/CMakeLists.txt (append only) (gate 4c review 2026-12-25: tests/evidence/bench_present/bench_present.cmake; backlog.cap_0068.ac01_mark_compatible_endpoint_model_unver and backlog.cap_0068.ac02_mark_replayed_cell_bench_record registered and passed in gate 4c)
- [x] T005 [P] Add planted bench folders in tests/evidence/bench_present/fixtures/: `local/` (provider `local`, model `qwen/qwen3.8-27b`, rows with served model `m-x`, one with the requested name), `claude/` (provider `claude`), `mock/` (`mock` true), `replay/` (4 rows of `usd` 1.0, one with `replayed_requests` 2 and `requests` 2, three with 0; `wire_log_totals.charged_usd` 3.0), `old/` (the same 4 rows without `replayed_requests`), `dup/` (one key twice), `bad-count/` (`replayed_requests` 5 with `requests` 2); no prompt text, request ids or keys (gate 4c review 2026-12-25: the seven fixture folders are tracked under tests/evidence/bench_present/fixtures/)

## Phase 3: User Story 1 - endpoint models shown as unverified claims (P1)

**Goal**: AC-1. **Independent test**: ac01.

- [x] T006 [US1] In tools/evidence/bench_present.cpp label each cell: `mock` when the summary's `mock` is true; else `provider_reported` when `provider` is "claude"; else `endpoint_claim_unverified` (unknown provider names included); `model_verified` always false; `served_model` = row `model`, empty → requested model; `model_differs` = served ≠ requested; counts `endpoint_claims`, `model_differs`; text output per the contract (the line "model verified: no") (gate 4c review 2026-12-25: converge.md FR-001..FR-003; backlog.cap_0068.ac01_mark_compatible_endpoint_model_unver passed in gate 4c)
- [x] T007 [US1] ac01 in tests/evidence/bench_present/bench_present.cmake: `local/` → every cell `endpoint_claim_unverified`, `model_verified` false, one `model_differs` false and the rest true; `claude/` → `provider_reported`; `mock/` → `mock` and note "mock: not a result"; across all three outputs the string `"model_verified":true` and "model verified: yes" never appear (planted fault "claimed name recorded as verified") (gate 4c review 2026-12-25: backlog.cap_0068.ac01_mark_compatible_endpoint_model_unver passed in gate 4c)

## Phase 4: User Story 2 - replayed cells flagged and excluded (P1)

**Goal**: AC-2. **Independent test**: ac02 and the writer test.

- [x] T008 [US2] In tests/tools/real_validation.cpp `cmdBench` (cell loop around `bench::generateRealArm`, rows written with `recordLine(cellsPath, cellJson(cell))`): read `checkpoint->replayed` under `checkpoint->m` before and after the cell; write the row as `Json row = cellJson(cell); row["replayed_requests"] = <delta or 0 without a checkpoint>;` and give the A4 row `replayed_requests` 0; change nothing else (cellJson, bench::Cell, result.json, resume rule, exit codes) (gate 4c review 2026-12-25: tests/tools/real_validation.cpp:6814-6822 (converge.md FR-004); test_real_validation_bench_replay passed in gate 4c)
- [x] T009 [US2] In tools/evidence/bench_present.cpp: replay state `replayed` (count > 0) / `not_replayed` (0) / `unknown` (field absent); refuse 7 `.row` when `replayed_requests` is not an integer from 0 to `requests`; refuse 7 `.duplicate_cell` for a repeated `arm|prompt|seed`; `usd_total` = Σ usd over cells not `replayed` (unknown included, as before); `usd_replayed_excluded` = Σ usd of `replayed`; `charged_usd_wire` from `wire_log_totals.charged_usd` or null; counts `replayed`, `replay_unknown`; amounts with six fraction digits (gate 4c review 2026-12-25: converge.md FR-005..FR-008; backlog.cap_0068.ac02_mark_replayed_cell_bench_record passed in gate 4c)
- [x] T010 [US2] ac02 in tests/evidence/bench_present/bench_present.cmake: `replay/` → `usd_total` 3.000000, `usd_replayed_excluded` 1.000000, `charged_usd_wire` 3.000000, the replayed cell `counted_in_total` false (planted fault: a sum over all rows gives 4.000000 and the case fails); `old/` → 4 `unknown`, `usd_total` 4.000000; `dup/` → 7 `duplicate_cell`; `bad-count/` → 7 `row`; `model_verified` false on every cell of `replay/` and `old/` (gate 4c review 2026-12-25: bench_present.cmake:81-99; backlog.cap_0068.ac02_mark_replayed_cell_bench_record passed in gate 4c)
- [x] T011 [US2] Create tests/qt/test_real_validation_bench_replay.cpp (picked up by the qt/test_*.cpp glob; link `mg_real_validation` and set TIMEOUT 300 next to the other real_validation tests in tests/qt/CMakeLists.txt): run the library's bench command in process with `--mock yes --checkpoint <tmp>/cp.jsonl` on one prompt, one seed and one arm, read cells.jsonl (`replayed_requests` 0 on every row), remove cells.jsonl, run the same command again with byte-identical options and the same `--checkpoint` file (a settings-mismatch exit 2 fails the test with that message), read the new rows (`replayed_requests` equal to `requests` on every model row, 0 on A4 rows); every path under QTemporaryDir; no provider, network or key (gate 4c review 2026-12-25: tests/qt/CMakeLists.txt:461-462; test_real_validation_bench_replay passed in gate 4c)

## Phase 5: Polish

- [x] T012 Run `governance.interface_index` in MODE=check (mg_evidence commands are not indexed; regenerate tests/resources/generated/reference/interfaces/interface-index.json only on a defect) and `governance.r6_test_honesty`; add the new Qt test to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops it (gate 4c review 2026-12-25: governance.interface_index and governance.r6_test_honesty passed in gate 4c; test_real_validation_bench_replay ran in the gate's product run, so no core-step row is needed)
- [X] T013 Run the targeted regex through the test token and record pass/fail in specs/1354-mg-1354-privacy-provider-experiment-runner-mg-evidence-system-presen/RESUME.md (recorded here, there is no RESUME.md: 2026-12-25, all pass. Gate 4c, run 20261225T034316Z, has every test of the regex but three; evidence.r7_skeleton, governance.cmake_script_policy and governance.r7_evidence_no_qt Passed in windows-ci run 51726190600 on main 462811aa3e, whose code is gate 4c's)

## Dependencies

T002–T005 first; US1 (T006–T007) and the presenter part of US2 (T009–T010) share bench_present.cpp, so in sequence;
T008 and T011 (writer) are independent of the presenter and can go in parallel with T006.

## Parallel examples

T005 with T002; T008 + T011 (real_validation.cpp, Qt test) beside T006 (bench_present.cpp).

## Implementation strategy

MVP = US1 (labels). Then US2 presenter, then the writer field and its Qt test.

## Gate 4c review (2026-12-25)

- T001 (waived by the lead later the same day): no RESUME.md was written. T013: three tests of the targeted regex (evidence.r7_skeleton, governance.cmake_script_policy, governance.r7_evidence_no_qt) are not in gate 4c's log; every other test of the regex passed there, and the CI full run has the three (see T013).

## Phase 6: Convergence

- [ ] T014 Run the exit-code cases of tests/evidence/bench_present/bench_present.cmake (sealed path 7, unreadable folder 3, no --run 2) on a build and show the planted fault "sealed path not checked" red per FR-009 (partial)
- [ ] T015 Add a folder that is not a bench run and a damaged run summary to case ac02 of tests/evidence/bench_present/bench_present.cmake, each refused with its own code, per Edge Cases "Damaged rows or summary" (partial)
