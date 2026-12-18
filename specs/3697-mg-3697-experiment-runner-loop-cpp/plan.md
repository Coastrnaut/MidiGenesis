# Implementation Plan: experiment runner loop decisions behind the review server (MG-3697, slice 2)

**Branch**: `feat/mg-3697-runner-loop` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3697-mg-3697-experiment-runner-loop-cpp/spec.md`

## Summary

The decisions of `run()` in `scripts/experiments/review/experiment.py` move into a new Qt-free C++ unit of
`mg_evidence`, `experiment_runner.cpp`. It is served as `runner.*` ops of the `mg_evidence review-serve` line protocol,
the same process slice 1 (MG-3696) uses for its `rows.*` ops.

The C++ is a step engine:
- The Python step script sends events: clock readings, CPU readings, capacity answers, cancel checks, the outcome of
  each worker, and the answers of the Python helpers.
- The C++ answers with the next actions, in order. An action is one of:
  - an ordered edit of a Python-owned object (the report, a row or a round);
  - a file write;
  - a dispatch of choices with a time cap;
  - a call to a named Python helper;
  - a capacity wait;
  - the end of the run.

Python keeps owning every dict. It applies the edits in the order given, so insertion order, object identity
(`report["decisions"]` holds the row objects themselves) and the bytes of `json.dumps` all stay as they were.

Equivalence is shown in two ways:
1. A one-time recorder runs the base revision's `run()` on scripted runs and commits the files and the report it
   gives. `core.experiment_runner_equiv` replays the same scripts through the new loop and compares byte for byte.
2. A planted funk-002 run is compared by hand before and after, with the FR-007 fields masked.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); Python 3.12 for the step script and the test.
**Primary Dependencies**: mg_core (mg::Json); mg_evidence_lib (canonjson: parseJson, pyFloatRepr; pyfmt: pyRound); slice 1's
experiment_rows unit, reached through experiment.py's Python wrappers (choose, account, group_results, record,
link_records, conditions).
**Storage**: the run's workspace files, unchanged; one committed test fixture.
**Testing**:
- new: CTest `core.experiment_runner_equiv` (Python `-I -B`);
- unchanged: every scripts/experiments/review/tests test, `core.experiment_rows_equiv` and `cli.experiment_*`.
**Target Platform**: Windows x64 for the record; Linux and macOS build the same portable code.
**Project Type**: CLI tool (mg_evidence) plus the experiment scripts.
**Performance Goals**: a run adds at most one pipe round trip per loop pass, per completion and per save. That is
small next to a comparison, which takes seconds. The poll interval stays 0.2 s.
**Constraints**:
- Qt-free C++ that reads no clock and starts no process;
- `std::stable_sort` only;
- no new `_WIN32`;
- Python's float, round and int rules;
- the old stop strings, word for word.
**Scale/Scope**: about 700 lines of C++; `run()` (about 345 lines) becomes `run()` plus an action driver, together at most 160 lines.

## Constitution Check

- I (native toolchains): portable C++ in mg_evidence; no new platform branches. PASS
- II (offline, deterministic core): the engine is a pure function of its events, with no network, clock or randomness.
  The run id stays random in Python, as before. PASS
- V (proportionate verification): fixture replay, a hand-checked dev run, and the unchanged existing tests. PASS
- VI (honest claims): the work kept in Python is listed in the spec (FR-010, "Kept in Python"). PASS
- VII (provenance): no private data in the fixture. The scripted runs use synthetic plans and a dev fixture. PASS
- CLAUDE.md, experiment Python: heavy logic moves into Qt-free C++ behind a tool command, and equivalence is proven on
  planted inputs before the old Python goes. PASS

Post-design re-check: still PASS. The ordered-edit design keeps Python as the owner of output order (research R2).

## Project Structure

### Documentation (this feature)

```text
specs/3697-mg-3697-experiment-runner-loop-cpp/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/review-serve-runner.md
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/experiment_runner.cpp        new: step engine (state, phases, stop rules, report edits)
tools/evidence/experiment_runner.h          new: runnerAnswer(op, request) -> reply text
tools/evidence/review_serve.cpp             dispatch "runner.*" ops; one engine per session id
tools/evidence/CMakeLists.txt               add the new sources
scripts/experiments/review/experiment.py    run() becomes the step loop; the old body is removed
scripts/experiments/review/tests/runner_equiv_test.py        new: scripted runs, --record mode, replay comparison
scripts/experiments/review/tests/runner_equiv.expected.json  new: the old loop's files and report (base revision named)
tests/cli/CMakeLists.txt                    register core.experiment_runner_equiv
```

**Structure Decision**: the engine sits beside slice 1's experiment_rows in tools/evidence. It reaches the rows
decisions through call actions to experiment.py's wrappers (choose, account, group_results, record, link_records,
conditions), which call the `rows.*` ops. A ranking or group decision is therefore still computed once, in
experiment_rows. The wrappers return Python dicts whose key order is the order the old code built them in; mg::Json
objects are sorted, so a direct C++ call would lose that order. Implementation note: the engine is a C++20 coroutine
(see data-model.md), not a thread, because `<thread>` does not compile in mg_evidence_lib, whose include path puts
tools/ledger/process.h ahead of the CRT header.

## Design decisions

See [research.md](research.md). In short:
1. **Decisions in C++, work in Python** (R1). The thread pool, the sleeps, the pressure polls, the file writes and the
   review-module helpers stay in Python.
2. **Python owns the dicts, and the C++ sends ordered edits** (R2). A value copied from a Python-owned object is copied
   by Python through a reference edit. It is never written back from the C++ copy.
3. **The clock is an input** (R3). The script reads `time.monotonic()` at the same points as the old loop and sends
   each reading.
4. **Python rounding** (R4). `round(x, n)` is reproduced exactly: the exact binary value is rounded to n decimals,
   halves to even.
5. **Exceptions are data** (R5). A worker exception arrives as {type, text}; a helper's raise comes back as an action
   that Python raises.
6. **Session per run** (R6). `runner.begin` returns a session id, and `runner.end` frees it. Several runs in one process
   (arm.py) use separate sessions.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|------|-----------|--------------------------------------|
| Ordered-edit protocol | Output bytes depend on dict insertion order and object identity | Rebuilding the report in C++ loses Python key order (mg::Json objects are sorted) |
| Python round in C++ (existing pyfmt pyRound) | elapsed, cpu and wait fields go through round(x, 4 or 3) | Rounding in Python would split one decision across two languages |
