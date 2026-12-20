# Tasks: Factory record from-cell (MG-3771)

**Input**: Design documents from `specs/3771-mg-3771-factory-record-from-cell/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md

**Tests**: requested by the acceptance criteria (AC-1..AC-5): one CMake script test on planted run folders and
additions to the runner's core check.

## Phase 1: Setup

- [ ] T001 Add `orchestration/factory_from_cell.cpp` to the orchestration sources in src/CMakeLists.txt next to factory_record.cpp, and register `cli.factory_from_cell` (EXE midigenesis, FIXTURE chart/funk-002.mgchart, DIR) in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Declare `FromCellInput {runDir, cell, songDir, poolPath, gateRef, nowUtc (test seam)}`, `FromCellResult {header, headerSha256, attempt, fallbacks}` and `recordFromCell` in include/midigenesis/orchestration/factory_from_cell.h, with the error codes of contracts/cli.md

## Phase 3: User Story 1 - One command turns a replied cell into a song record (P1) MVP

**Goal**: from-cell writes a record that passes check, post and deliver. **Independent test**: cli.factory_from_cell AC-1 part.

- [ ] T003 [US1] Implement reading (run.json, cell row, latest attempt-K record.json, pool brief N via `--pool` or RUN/../pool.json, sheet via findSheet or a sheet file beside the run folder checked against sheet_sha256) and the header build of spec FR-002 plus the `from_cell` block (`mg.factory.from_cell/1`, attempt, fallbacks) in src/orchestration/factory_from_cell.cpp
- [ ] T004 [US1] Implement the write: refuse a song folder holding files (`factory.record_exists`); writeHeader; copy request.txt, system.txt (when present), send event (author tool midigenesis-factory, version build.version, reason `runner_send_attempt_K`, data {attempt first, user_sha256, system_sha256 or absent}); copy reply.txt; result event with resultFromAttempt data (reason `runner_attempt_K`); remove the folder this call created on any write failure (FR-011) in src/orchestration/factory_from_cell.cpp
- [ ] T005 [US1] Add `factory record from-cell --run --cell --song [--pool] [--gate-ref]` to cmdRecord and the usage text in src/cli/factory_cli.cpp (exit 2 usage, 3 io, 4 parse, 5 refusals); print `from-cell: cell N attempt K header SHA fallbacks n` and one `fallback FIELD: SOURCE` line each
- [ ] T006 [US1] Plant a run folder (pool from `factory pool`, request/system from `factory prompt --out-dir`, run.json rows with their sha256s, run-id.json, attempt-1 with a build block, send identity, bench done, the funk-002 chart as reply) and check from-cell → record check (state replied) → post → deliver, and header fields equal to the planted values with 0 fallbacks, and a second call refused with factory.record_exists, in tests/cli/factory_from_cell.cmake

## Phase 4: User Story 2 - Unsafe cells are refused, nothing written (P1)

- [ ] T007 [US2] Implement the refusal checks of FR-004/FR-005 (not replied/class/bench/reached_model, mock, void, void_rule, plugins, cell mismatch, cell not planned, no attempt, text hash mismatch → factory.from_cell_refused; route not cli → factory.from_cell_route; prompt user/system/brief mismatch or unresolvable sheet → factory.from_cell_prompt; bad pool → factory.from_cell_pool), all before any write, in src/orchestration/factory_from_cell.cpp
- [ ] T008 [US2] Add refusal cases (not replied, mock, void, plugins, prompt mismatch, route api, no attempt) each exiting 5 with its code and leaving no song folder, in tests/cli/factory_from_cell.cmake

## Phase 5: User Story 3 - Original times (P1)

- [ ] T009 [US3] Pass started_at_utc / ended_at_utc as EventInput::utc for the send and result events and as the header's created time in src/orchestration/factory_from_cell.cpp
- [ ] T010 [US3] Assert the two events' time.utc equal the planted started_at_utc and ended_at_utc and created.utc equals started_at_utc, in tests/cli/factory_from_cell.cmake

## Phase 6: User Story 4 - Older run folders, marked (P1)

- [ ] T011 [US4] Implement the fallbacks of FR-007 (run_id ← run.json label; version/commit ← envelope.json builds.made.id `midigenesis V@C`; binary ← bench.settings.binary_sha256; gate ← --gate-ref or gated false; times ← started_at/ended_at epoch or now) each appended to from_cell.fallbacks, and `factory.from_cell_build` when no build can be named, in src/orchestration/factory_from_cell.cpp
- [ ] T012 [US4] Add an older planted folder (no run-id.json, no run_id/build in the attempt, envelope.json, epoch-only times) with and without --gate-ref, checking the fallback list and values, and the no-envelope refusal, in tests/cli/factory_from_cell.cmake

## Phase 7: User Story 5 - The runner records what the header needs (P1)

- [ ] T013 [P] [US5] Add `RunOptions::gateRef` and `kRunIdSchema = "mg.factory.run_id/1"` in include/midigenesis/ai/factory.h
- [ ] T014 [US5] Write run-id.json once (run_id `run-YYYYMMDDTHHMMSSZ-<label first 12 hex>`, created_utc) when planRun creates a new folder, and add `run_id` (when run-id.json exists) and `build {version, commit, binary_sha256, gated, gate_ref when gated}` to every attempt record, in src/ai/factory/factory_run.cpp
- [ ] T015 [US5] Parse `--gate-ref TEXT` (1..200 characters, no line break, else cli.usage) for run, rerun and interleave into RunOptions::gateRef / InterleaveOptions base, and document it in the usage text (`--detach` already passes every option on), in src/cli/factory_batch_cli.cpp
- [ ] T016 [US5] Check run-id.json after plan (kept by a second plan), run_id and build block with gated false, and gated true with gate_ref when gateRef is set, and that an older folder (run.json without run-id.json) run again gets no run-id.json and no run_id, in tests/core_standalone/factory_run_check.cpp

## Phase 8: Polish

- [ ] T017 [P] Document from-cell and --gate-ref in docs/cli/README.md
- [ ] T018 Build midigenesis, midigenesis_ws and mg_core_tests through the build token; run `cli\.factory_(from_cell|record|post|deliver|notes)|core\.factory_(run|interleave|record)` and the cli suite subset touched; then `ctest --preset agent-ninja-product` once (tests/ and CMake changed)

## Dependencies

T001-T002 first; US1 (T003-T006) before US2-US4 (same source file, sequential); US5 (T013-T016) independent of US1-US4
(different files) and may run in parallel; T017 any time; T018 last.

## Parallel example

T013/T014/T015 (runner) beside T003-T012 (from-cell); T017 beside either.

## Implementation strategy

MVP is US1 with the fallbacks of US4 (Music's existing F200 folders are older folders); then refusals, times, runner.
