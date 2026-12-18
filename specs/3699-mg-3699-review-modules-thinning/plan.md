# Implementation Plan: review-module helpers behind the review server (MG-3699, slice 4)

**Branch**: `feat/mg-3699-review-modules` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3699-mg-3699-review-modules-thinning/spec.md`

## Summary

Thirteen pure helpers of the review modules move into a new Qt-free C++ unit of `mg_evidence`, served as `review.*`
ops of `mg_evidence review-serve` (MG-3618):
- chart_review: match_cost, scope_cost, expanded_cost, compare, check_patch, near_ties, omissions, name_overlap,
  lead_selection;
- catalog_review: observations;
- morph: grid_diagnostics, choose_profiles;
- deliver_review: match.

experiment.py's edit_fields becomes the `rows.edit_fields` op of MG-3696's unit. The Python-semantics utilities and the
ordered answer writer move out of experiment_rows.cpp into a shared header, `py_values.h`, used by both units.

Each Python name stays a short wrapper. chart_review gains one call helper, `_serve(op, **args)`, that the other three
modules use through their existing `cr` import. A wrapper sends only the fields the helper reads, parses the JSON text
answer, raises what the old code raised and reattaches the caller's own objects where the old code copied them
(compare's scores, the lead selection's policy, the order of the metric maps).

Equivalence:
1. A committed fixture of the old helpers' answers on planted cases, recorded from a snapshot of f571f1fe9.
2. A new CTest test, core.review_modules_equiv, compares the new path with that fixture byte for byte.
3. The planted funk-002 run of MG-3696, compared by hand before and after on the same binaries.
4. MG-3696's core.experiment_rows_equiv still passes after the header move.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); Python 3.12 for the wrappers and the test.

**Primary Dependencies**: mg_core (mg::Json); mg_evidence_lib (canonjson).

**Storage**: none. One committed test fixture (JSON).

**Testing**: core.review_modules_equiv (new), core.experiment_rows_equiv, the core.experiment_* and cli review tests,
mcp.chart_cli_parity.

**Target Platform**: Windows x64 for the record; Linux and macOS build the same portable code.

**Project Type**: CLI tool (mg_evidence) plus the experiment scripts.

**Performance Goals**: one pipe round trip per call; wrappers send only the fields read (observations sends the event
fields it uses, match sends the catalogue's three used fields, near_ties the chart and midi scores).

**Constraints**: Qt-free; `std::stable_sort` only; no new `_WIN32`; byte-identical answers; Python semantics for
equality, truth, number types, floor division and modulo and the order of errors; review_evidence.py and accept.py
unchanged; experiment.py's run() and morph_stdio.py untouched.

**Scale/Scope**: about 700 lines of C++ and at least 200 lines fewer in the Python modules.

## Constitution Check

- I (native toolchains): portable C++ in mg_evidence; no new platform branches. PASS
- II (offline, deterministic core): no network, clock or randomness; pure functions. PASS
- V (proportionate verification): fixture comparison, the hand-checked run and the unchanged tests. PASS
- VI (honest claims): the kept-in-Python list is explicit (spec FR-008). PASS
- CLAUDE.md, experiment Python: logic moves into Qt-free C++ behind a tool command, equivalence proven on planted inputs
  before the old Python goes. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
tools/evidence/py_values.h                  new: Python-semantics utilities and the ordered answer writer (moved)
tools/evidence/experiment_rows.cpp          uses py_values.h; adds edit_fields
tools/evidence/review_modules.h/.cpp        new: the 14 review.* helpers, Json reviewAnswer(op, request)
tools/evidence/review_serve.cpp             dispatch "review.*" ops
tools/evidence/CMakeLists.txt               add review_modules.cpp
scripts/experiments/review/chart_review.py  _serve helper; 9 helpers become wrappers
scripts/experiments/review/catalog_review.py, morph.py, deliver_review.py   wrappers
scripts/experiments/review/experiment.py    edit_fields wrapper only
scripts/experiments/review/tests/review_modules_equiv_test.py        new: planted cases, --record, comparison
scripts/experiments/review/tests/review_modules_equiv.expected.json  new: old answers (base revision named)
tests/cli/CMakeLists.txt                    register core.review_modules_equiv
```

## Design decisions

See [research.md](research.md) and [contracts/review-serve-review.md](contracts/review-serve-review.md).
