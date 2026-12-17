# Implementation Plan: Arm driver for experiment arms (MG-3651)

**Branch**: `feat/mg-3651-factory-batch` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

One short Python entry, `scripts/experiments/review/arm.py`, runs a declared arm: it validates an `mg.experiment.arm/1`
declaration, pins it in the workspace, runs each item through `experiment.run` in its own folder, writes each item record
before printing, and builds the arm receipt by grouping the items' MG-3647 receipts per parent chart and lead and merging
each group with `coverage.merge`. `experiment.py`'s `main` forwards a first argument `arm` to `arm.main`, so the
installed `midigenesis experiment arm ...` reaches it with no C++ change.

## Technical Context

**Language/Version**: Python 3.12 (`python -I`), the experiment package only (CLAUDE.md Python exception for
`scripts/experiments/`).
**Primary Dependencies**: experiment.py (run, capacity_block, wait_for_capacity), coverage.py (merge), review_queue.py
(atomic, load, safe, require, fingerprint, digest, Pressure).
**Storage**: files in the arm workspace (contracts/arm.md).
**Testing**: `scripts/experiments/review/tests/arm_test.py`, registered as CTest `core.experiment_arm` beside
`core.experiment_coverage` (same Windows and Python condition, `MG_BIN_DIR`).
**Target Platform**: Windows of record; the package code is portable.
**Project Type**: CLI script in the experiment package.
**Performance Goals**: no overhead beyond the items' experiments.
**Constraints**: no provider call, no new process start, no network; readable Python about 150-200 lines.
**Scale/Scope**: 1..256 items per arm.

## Constitution Check

- I Native toolchains: no build change; one CTest line. Pass.
- II Offline, deterministic core: offline only, no network; mg_core untouched. Pass.
- III Modular: a separate entry beside coverage.py; experiment.py gains only a forwarder. Pass.
- IV MIDI correctness: no MIDI change. Pass.
- V Proportionate verification: one targeted test on the dev fixture. Pass.
- VI Honest quality: the receipt is evidence only; INCOMPLETE is never shown as complete. Pass.
- VII Provenance and privacy: dev fixture only, no private charts; identity recorded. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

```text
specs/3651-mg-3651-arm-driver/  plan.md research.md data-model.md contracts/arm.md quickstart.md
scripts/experiments/review/arm.py                 (new)
scripts/experiments/review/experiment.py          (main forwards `arm`)
scripts/experiments/review/tests/arm_test.py      (new)
tests/cli/CMakeLists.txt                          (core.experiment_arm)
src/CMakeLists.txt                                (arm.py in the package file list)
docs/cli/README.md                                (one short section)
```

**Structure Decision**: a new file is needed because arm.py is a separate entry (like coverage.py); everything it reuses
stays where it is.
