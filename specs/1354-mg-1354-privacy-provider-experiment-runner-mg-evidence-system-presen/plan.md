# Implementation Plan: Present bench records honestly: unverified endpoint models and replayed cells (MG-1354)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1354-mg-1354-privacy-provider-experiment-runner-mg-evidence-system-presen/spec.md`

## Summary

Two parts:

1. **Writer (bench)**: the paid client's bench loop (tests/tools/real_validation.cpp, `cmdBench`: cell loop
   6655..6705, `recordLine(cellsPath, cellJson(cell))` at 6687) adds `replayed_requests` to each row: the increase of the
   checkpoint's replay counter (`Checkpoint::replayed`, 1485, raised by `ReplayProvider::send` at 1623 when it serves a
   saved answer; the bench keys replays by the cell key `currentKey`, 6631) across that cell's `generateRealArm` call; 0
   without a checkpoint. `cellJson` (6486) and `bench::Cell` (include/midigenesis/evolution/comparative_benchmark.h:97)
   are not changed, so the bench report schema and its goldens stay as they are.
2. **Presenter (mg_evidence)**: a new read-only command `mg_evidence bench-present --run DIR [--json]` reads the run's
   `result.json` (`command` `bench`, `provider`, `model`, `mock`, `wire_log_totals.charged_usd`; written at 6708..6740)
   and `cells.jsonl` (rows with `arm`, `prompt`, `seed`, `model`, `requests`, `usd`, optional `replayed_requests`) and
   writes `mg.evidence.bench_present/1`: per cell a model label (`endpoint_claim_unverified` for every provider other
   than `claude`, `provider_reported` for `claude`, `mock` for mock runs), `model_verified` false always,
   `model_differs`, replay state (`replayed` / `not_replayed` / `unknown`); totals `usd_total` (cells not replayed;
   unknown cells counted as before), `usd_replayed_excluded`, `charged_usd_wire`, counts. Exit 0, 7 refused, 3
   unreadable, 2 usage.

**Operator boundary**: real bench runs are owner- or operator-run; no agent task runs one. Tests use the bench's mock
adapter in process (no provider, no network) and planted folders.

## Technical Context

**Language/Version**: C++20. Writer: mg_real_validation (Qt Core, test tool library). Presenter: mg_evidence (Qt-free,
network-free).

**Primary Dependencies**: presenter — tools/evidence `cli.h`, `files.h`, `refusals.h` (`refusedPath`), `canonjson.h`;
mg_core `midigenesis/core/json.h`. Writer — existing `Checkpoint`, `ReplayProvider`, `recordLine`.

**Storage**: none new (one extra field per bench row; the presenter writes only its report to stdout)

**Testing**:
- `backlog.cap_0068.ac01_mark_compatible_endpoint_model_unver` and `backlog.cap_0068.ac02_mark_replayed_cell_bench_record`:
  cmake -P script tests/evidence/bench_present/bench_present.cmake (`-DCASE=ac01|ac02`) over
  `$<TARGET_FILE:mg_evidence>` and planted run folders (PASS_REGULAR_EXPRESSION "bench present acNN: OK"), registered in
  tests/evidence/CMakeLists.txt.
- Writer: Qt test tests/qt/test_real_validation_bench_replay.cpp (picked up by the `qt/test_*.cpp` glob as
  `test_real_validation_bench_replay`): a mock bench with `--checkpoint` runs once, its `cells.jsonl` is removed, the
  same command runs again; every row of the second run has `replayed_requests` equal to its `requests`, the first run's
  rows have 0; then `bench-present` is not called from Qt (the evidence test covers it). The test name follows the glob
  rule, not the `backlog.cap_0068.*` pattern (noted in the report; the AC-2 test of record is the evidence test).

**Target Platform**: Windows x64 of record; Linux/macOS development builds

**Project Type**: CLI tooling (research evidence tool) + one field in the paid-run client

**Performance Goals**: 1,000-row bench folder presented well inside the 300 s timeout

**Constraints**: presenter reads only the named folder; nothing sent; report holds labels, counts and amounts only (no
prompt, answer, request id, key label, path); the bench's USD, resume and summary unchanged; zero outbound connections in tests

**Scale/Scope**: presenter ~220 lines; writer ~6 lines; two test files, fixtures

**Shared with**: sibling experiment-runner ids MG-1322/1323/1324/1326/1341/1350/1351/1352/1353 append to
tools/evidence/commands.cpp, commands.h, tools/evidence/CMakeLists.txt and tests/evidence/CMakeLists.txt (append-only
lines). tests/tools/real_validation.cpp is shared with many ids (MG-1079, MG-1109, MG-1127, MG-1134, MG-1215…); this
feature touches only the bench row write in `cmdBench`. This feature owns `tools/evidence/bench_present.cpp`, the
`bench-present` command, schema `mg.evidence.bench_present/1`, `tests/evidence/bench_present/` and
tests/qt/test_real_validation_bench_replay.cpp.

## Constitution Check

- I Native toolchains: C++/CMake. PASS
- II Local-first, offline, deterministic: presenter offline, no clock; writer change runs only inside an operator run;
  tests use mock adapters. PASS
- III Safe optional integrations: no send, no resend; replayed answers already never resend (unchanged). PASS
- V Proportionate verification: planted folders for both ACs and one in-process mock bench for the writer. PASS
- VI Honest claims: an endpoint's model name is labelled as its claim; nothing is labelled verified; mock labelled; no
  double-counted money. PASS
- VII Privacy: no content, request id, key label or path in the report. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1354-mg-1354-privacy-provider-experiment-runner-mg-evidence-system-presen/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/bench-present.md
└── checklists/requirements.md, checklists/bench-present.md
```

### Source Code (repository root)

```text
tests/tools/real_validation.cpp                       # cmdBench: replayed_requests per row
tools/evidence/bench_present.cpp                      # bench-present
tools/evidence/commands.h, commands.cpp, CMakeLists.txt   # shared lists, append only
tests/evidence/bench_present/bench_present.cmake      # CASE=ac01|ac02
tests/evidence/bench_present/fixtures/                # planted bench folders (local, claude, mock, old rows)
tests/evidence/CMakeLists.txt                         # the two backlog.cap_0068 tests
tests/qt/test_real_validation_bench_replay.cpp        # writer check, mock adapter, in process
```

**Structure Decision**: presenter in the evidence tool (read-only, Qt-free), writer change kept to one field. New CLI
name `mg_evidence bench-present`, new schema `mg.evidence.bench_present/1`; mg_evidence commands are not in the
interface index (same as MG-1352), so no regeneration is planned; the build agent re-runs its check. The new Qt test
starts no new driver program for PASS_REGULAR_EXPRESSION (QtTest exit code), so no honesty-reasons row is needed; the
evidence tests use cmake -P over mg_evidence like the siblings.

## Splits

- None. Verifying the endpoint's real model (a probe) is out of scope (spec Assumptions).

## Complexity Tracking

None.
