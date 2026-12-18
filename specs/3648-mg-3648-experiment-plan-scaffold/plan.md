# Implementation Plan: Experiment plan scaffold from a step and its parent

**Branch**: `feat/runner-fixes-1217` (spec folder `specs/3648-mg-3648-experiment-plan-scaffold`) | **Date**: 2026-12-17 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3648-mg-3648-experiment-plan-scaffold/spec.md`

## Summary

Add a `scaffold` subcommand to the experiment runner script (scripts/experiments/review/experiment.py). It reads the
parent and step charts lane by lane and section by section with `midigenesis chart-extract`, writes one indexed edit
item per changed note into one choice, pins the reference, adds a `$fields` documentation block, refuses kit and mix
values outside the allowed forms, and by default runs the plan through the runner in a scratch workspace to prove the
candidate chart equals the step byte for byte. The runner accepts and ignores `$fields`. A round-trip test on the
funk-002 dev fixture and a README section complete it.

## Technical Context

**Language/Version**: Python 3.12 (the experiment pipeline's interpreter; `python -I -B`)

**Primary Dependencies**: the package's own modules (review_queue helpers `atomic`, `digest`, `load`, `safe`,
`binding`; review_evidence for hashing and canonical JSON; coverage.expected for the lane list) and the `midigenesis`
CLI (`chart-extract`, `midi-export`). No new dependency.

**Storage**: files: the plan JSON (written atomically), an exported parent MIDI when none exists, and a temporary
scratch workspace for verification.

**Testing**: a plain Python test script run by CTest (`core.experiment_scaffold`) with the binary folder as argument
and MG_BIN_DIR, like core.experiment_coverage.

**Target Platform**: Windows x64 (runs of record); the script stays portable where the runner is.

**Project Type**: CLI tooling inside the experiment pipeline.

**Performance Goals**: scaffolding a funk-002-sized chart (10 sections, 7 lanes) in under a minute including
verification on the dev machine; extraction is one `chart-extract` call per lane and section per chart.

**Constraints**: Python only (no native build); hashing and canonical JSON through review_evidence helpers; the
runner's 4096-edit cap; inputs stay outside the verification workspace; QUIET and the pressure wait apply to
verification.

**Scale/Scope**: one step per call; up to 4096 changed notes.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: no build change; Python is the allowed experiment-pipeline exception (CLAUDE.md). PASS.
- II Offline, deterministic core: no network, no model; mg_core untouched. Same inputs give the same plan bytes
  (canonical JSON, sorted edits). PASS.
- III Modular, optional integrations: no new integration; uses the existing CLI. PASS.
- IV Verified MIDI correctness: the parent and step files are never written; the exported parent MIDI goes beside the
  plan, written once. Verification proves the result by sha256. PASS.
- V Proportionate verification: one focused round-trip test plus refusal cases; the runner's existing tests cover the
  `$fields` key being ignored. PASS.
- VI Honest claims: the report says `reproduced` true only after a matching hash; null and false are reported as such.
  PASS.
- VII Provenance and privacy: the test uses the repository's dev fixture only; no private chart. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3648-mg-3648-experiment-plan-scaffold/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/scaffold-cli.md
├── checklists/
└── tasks.md            (speckit-tasks)
```

### Source Code (repository root)

```text
scripts/experiments/review/experiment.py          # scaffold subcommand; runner accepts "$fields"
scripts/experiments/review/tests/scaffold_test.py # round trip, refusals, $fields, kit/mix
tests/cli/CMakeLists.txt                          # core.experiment_scaffold
docs/cli/README.md                                # command, options, plan schema
```

**Structure Decision**: everything lives in the existing experiment script (CLAUDE.md: add to an existing file unless a
new one is clearly needed); the test is a new file beside the other review tests.

## Complexity Tracking

No constitution violations.
