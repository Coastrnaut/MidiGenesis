# Tasks: Say what "accepted" means in the benchmark report

**Input**: Design documents from `specs/1909-mg-1909-experiment-runner-mg-evidence-researcher-persist-part-4/`
**Tests**: planted cases first (constitution Principle V). Tests are written, not run; a task that runs a test stays open with
"run deferred to the final test run".

## Phase 1: User Story 1 - A reader knows what "accepted" means (P1)

**Goal**: one place explains both values. **Independent Test**: `docs.bench_field_name`.

- [X] T001 [US1] Write `tests/docs/bench_field_name/bench_field_name.cmake`: it reads the benchmark document, joins wrapped lines and looks for each required statement; on planted copies without the cell statement, without the `turns` statement and with no document at all it must fail and name the document and the missing statement (FR-004).
- [X] T002 [US1] Add the statements of FR-001 and FR-002 to `docs/lab/engineering/benchmarks/round2-comparative-tuning.md`.
- [X] T003 [US1] Add the same explanation as comments at `TurnRecord::accepted` and `Cell::accepted` in `include/midigenesis/evolution/comparative_benchmark.h` (FR-003); change no name (FR-005).

## Phase 2: Registration and evidence

- [X] T004 Register `docs.bench_field_name` in `tests/repo_check/CMakeLists.txt` and add its row in `tests/test-audit.tsv` (the disposition table holds governance tests only).
- [X] T005 Run the test `docs.bench_field_name` (quickstart.md). Run deferred to the final test run. (met: it passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

T001 -> T002 -> T004 -> T005; T003 can go beside T002. MVP: all.
