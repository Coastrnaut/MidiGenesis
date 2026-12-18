# Implementation Plan: experiment.py row helpers behind the review server (MG-3696, slice 1)

**Branch**: `feat/mg-3696-thin-experiment` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3696-mg-3696-experiment-script-thinning/spec.md`

## Summary

Thirteen pure row helpers of `scripts/experiments/review/experiment.py` move into a new Qt-free C++ unit of
`mg_evidence`. They are served as `rows.*` ops of the existing `mg_evidence review-serve` line protocol (MG-3618), which
already runs once per Python process. The helpers are:
- routes, observed, conditions and choose;
- account, check_groups and group_results;
- record and link_records;
- key_status, term_values, term_points and bundle_fields.

experiment.py keeps each name as a one-line wrapper. A wrapper sends the arguments and receives the answer as JSON text in
Python's insertion order, then parses it with json.loads. It converts to the old type where needed: a set, a tuple, or the
caller's own choice objects for routes.

Equivalence is shown in three ways:
1. A committed fixture of the old helpers' answers on planted cases. A one-time recorder makes it from the base
   revision's experiment.py.
2. A new test, core.experiment_rows_equiv, compares the new path to that fixture byte for byte.
3. A planted funk-002 run is compared by hand, before and after, on the same binaries.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); Python 3.12 for the wrappers and the test.

**Primary Dependencies**: mg_core (mg::Json); mg_evidence_lib (canonjson: parseJson, pyFloatRepr).

**Storage**: none. There is one committed test fixture (JSON).

**Testing**: CTest core.experiment_rows_equiv (Python, `-I -B`), plus the existing core.experiment_*, cli.* review tests
and mcp.chart_cli_parity.

**Target Platform**: Windows x64 for the record; Linux and macOS build the same portable code.

**Project Type**: CLI tool (mg_evidence) plus the experiment scripts.

**Performance Goals**: one pipe round trip per helper call. `conditions` sends only the rows it reads: the dependencies and
their alias targets.

**Constraints**:
- Qt-free;
- `std::stable_sort` only;
- no new `_WIN32`;
- byte-identical answers;
- Python semantics for equality, truth, number types and the order of errors.

**Scale/Scope**: about 350 lines of C++ and about 160 lines fewer in experiment.py.

## Constitution Check

- I (native toolchains): portable C++ in mg_evidence; no new platform branches. PASS
- II (offline, deterministic core): no network, clock or randomness; pure functions. PASS
- V (proportionate verification): the fixture comparison and the hand-checked run, plus the unchanged existing tests. PASS
- VI (honest claims): the kept-in-Python list is explicit (spec, FR-008). PASS
- CLAUDE.md, experiment Python: logic moves into Qt-free C++ behind a tool command, and equivalence is proven on
  planted inputs before the old Python goes. PASS

## Project Structure

```text
tools/evidence/experiment_rows.cpp          new: the 13 helpers, Python-semantics utilities, ordered answer writer
tools/evidence/experiment_rows.h            new: Json rowsAnswer(op, request)
tools/evidence/review_serve.cpp             dispatch "rows.*" ops
tools/evidence/CMakeLists.txt               add experiment_rows.cpp
scripts/experiments/review/experiment.py    13 helpers become wrappers over _rows(op, ...)
scripts/experiments/review/tests/rows_equiv_test.py         new: planted cases, --record mode, comparison
scripts/experiments/review/tests/rows_equiv.expected.json   new: old answers (base revision named)
tests/cli/CMakeLists.txt                    register core.experiment_rows_equiv
```

## Design decisions

See [research.md](research.md). In short:
1. The answer is carried as text written in insertion order.
2. Python's equality, truth and number rules are reproduced.
3. What the old helper raised comes back as a {"raises": ...} answer, and the wrapper raises it.
   review_evidence.py stays unchanged, because its sha256 is in every result.json.
4. `conditions` and `routes` send order-carrying lists instead of dicts.
5. Sub-objects copied from inputs (delta, base.role) are written in sorted key order. Every producer already writes
   them sorted (chart before midi), so this matches.
