# Implementation Plan: CHART crossings read with velocity_range held at O (official reading)

**Branch**: `feat/mg-3702-velocity-frozen-crossings` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3702-mg-3702-chart-velocity-frozen-crossings/spec.md`

## Summary

The independent acceptance (`scripts/experiments/review/accept.py`) compares the CHART with the 0.90 goal. Under owner
decision 242 it compares the official CHART instead: expression.velocity_range is held at O's value whenever the step
widened it.

One pure helper computes the official reading and the two record-only readings (decision_184 and cap05) from the
scorer documents of the step and O. Those documents are already produced in the same invocation, with the same
binary, dialect, weights and lead.

The single verdict, the witness goal margin, the batch rows, the rule_hashes record (rule VRO_242) and the experiment runner's
acceptance row carry the reading. The product C++ is unchanged.

## Technical Context

**Language/Version**: Python 3.12 (the experiment and review exception, run with `python -I`)
**Primary Dependencies**: the existing review scripts (accept.py, review_evidence.py) and the product `midigenesis suggest` JSON (read only)
**Storage**: none (verdict JSON on stdout, or the existing `--out` folder)
**Testing**: a new synthetic test, `scripts/experiments/review/tests/velocity_official_test.py`, registered in CTest
as `cli.chart_velocity_official` beside cli.chart_accept. accept_test, score_batch_test, runner_fixes_test and
witness_test are rerun.
**Target Platform**: Windows of record; the script is platform-neutral
**Project Type**: review tooling (scripts/experiments/review)
**Performance Goals**: no extra scorer starts (O is already scored)
**Constraints**: product scores byte-identical; no private charts in the repository; Qt-free core untouched
**Scale/Scope**: about 80 lines in accept.py, about 5 in experiment.py, one test of about 150 lines

## Constitution Check

- I (native toolchains): no change.
- II (offline, deterministic core): no network. The helper is a pure function.
- III (modular engines): the review scripts only; mg_core and Qt are untouched.
- IV (MIDI correctness): no MIDI is written.
- V (proportionate verification): synthetic planted tests plus a local real-case check, with the counts committed.
- VI (honest claims): record-only readings are labelled; the official reading is the only one that decides.
- VII (provenance and privacy): O's scorer sha256 is printed. Music's private charts and scores stay outside the
  repository; only a hash and the counts are committed.

Gate: PASS (no violations).

## Project Structure

### Documentation (this feature)

```text
specs/3702-mg-3702-chart-velocity-frozen-crossings/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/official-reading.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
scripts/experiments/review/accept.py          # official_reading(), verdict goal cause, out["official"], witness goal, rule VRO_242, batch rows
scripts/experiments/review/experiment.py      # acceptance row carries the official reading
scripts/experiments/review/tests/velocity_official_test.py   # new, synthetic
tests/cli/CMakeLists.txt                      # register cli.chart_velocity_official (+ MG_BIN_DIR environment list)
tests/r6/end_user_paths/honesty-reasons.json  # only if the new test uses PASS_REGULAR_EXPRESSION (it does not: exit status decides)
```

**Structure Decision**: Extend the existing acceptance script in place. A new test file is needed, because
accept_test.py is already long and is scoped to MG-3628.

## Complexity Tracking

None.
