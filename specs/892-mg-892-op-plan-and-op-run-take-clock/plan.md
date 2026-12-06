# Implementation Plan: `op plan` and `op run` take `--clock`

**Branch**: `feat/mg-887-893-amend1206b` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: specs/892-mg-892-op-plan-and-op-run-take-clock/spec.md; scope and acceptance from the MG-892 entry of
docs/lab/engineering/autocreator.md (amendment followups1206b).

## Summary

The operator wrapper (scripts/experiments/studio.py) starts the experiment runner (scripts/experiments/run_experiment.py)
through the `runner-dry-run` and `runner` templates without a clock, so the runner's `started_utc`/`ended_utc`
(result.json) and the deviations file carry the wall clock, the child records hash different files every time, and an
agent-free replay mismatches (cli.r6_operator_wrapper_smoke documents this). The runner already accepts `--clock` and
writes it verbatim. Fix: `op plan` and `op run` declare `--clock`, validate it (UTC, whole or millisecond seconds, a real
date) before any session change or child start, and splice `--clock T` into the runner argv through a `{clock}`
placeholder that is empty without the option.

## Technical Context

**Language/Version**: Python 3 standard library (`python -I`), CMake script tests.
**Primary Dependencies**: operator wrapper (MG-729/737/740), runner (MG-666 planted root, entry E93).
**Storage**: session folders under the test's WORK folder.
**Testing**: new `governance.r6_operator_clock` (cmake -P); unchanged `governance.r6_operator_wrapper_table`,
`governance.r6_operator_wrapper_schema`, `cli.r6_operator_wrapper_smoke`.
**Target Platform**: Windows x64.
**Project Type**: experiment pipeline (scripts/experiments/, the only allowed Python).
**Performance Goals**: the new test runs the E93 plan+run twice and one replay (about the smoke test's time).
**Constraints**: without `--clock` argv and outputs byte-identical to today; validation before any process starts.
**Scale/Scope**: verb option table, one validator, two templates, guide rows, one test file and its registration.

## Constitution Check

- Python only in scripts/experiments/: wrapper change in studio.py; test in CMake. PASS
- Offline, no provider, no budget: E93 on the planted root. PASS
- No silent defaults: no clock unless given; the plan never sets the run's clock. PASS
- Exit-code table: the one EXIT table; invalid value -> `validation` (5). PASS

## Design

1. `VERB_OPTIONS["plan"]` and `["run"]` gain `"clock": "value"`.
2. `clock_args(opts)`: none -> `[]`; else the value must match `^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}(\.\d{3})?Z$` and
   parse as a calendar date-time, else `OpError("validation", "op.validation.clock", "field clock: ...")`; returns
   `["--clock", T]`. Called first in both verbs (before `Session(...)`), so no session is created and no child starts.
3. Templates `runner-dry-run` and `runner` gain a `{clock}` list placeholder (spliced like `{build}`); `fill` treats it
   as a list; the planned runner argv in plan.json gets the plan's clock args.
4. op-cli.md: Verbs rows for `plan` and `run` show `[--clock T]`, exit code 5, and that each verb uses its own clock;
   Templates rows show `[--clock T]`; the smoke test's change note stays true (it runs without the option).
5. `tests/r6/operator/wrapper/wrapper_clock.cmake`: plant the runner root twice; session `clk` in two session folders,
   `op plan E93 --clock T` and `op run --clock T` in each; compare plan.json, scratch/plan and scratch/run files and
   transcript.jsonl byte for byte; read manifest.json `started_utc`/`ended_utc` == T in both runner folders; `op replay`
   gives `replayed`; invalid clocks: `op plan ... --clock 2026-13-01T00:00:00Z` exits 5 `op.validation.clock`, no
   session folder; `op run --clock yesterday` on a planned session exits 5 and the transcript is unchanged.
   Registered as governance.r6_operator_clock next to the MG-729 checks in tests/governance/CMakeLists.txt.

## Project Structure

scripts/experiments/studio.py, docs/lab/engineering/rounds/round6/operator/op-cli.md,
tests/r6/operator/wrapper/wrapper_clock.cmake (new), tests/governance/CMakeLists.txt.

## Complexity Tracking

None.
