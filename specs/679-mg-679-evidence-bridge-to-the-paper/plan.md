# Implementation Plan: Evidence bridge to the paper

**Branch**: `feat/mg-691-album-export-commands` (slot 8 feature group) | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/679-mg-679-evidence-bridge-to-the-paper/spec.md`

**Predecessors**: MG-666 (R6-002 runner: result.json/manifest.json format, frozen entry hashes); pass.

## Summary

`scripts/experiments/evidence.py` (research-only Python, `python -I`, standard library) reads the frozen entries
(freeze.py) and every `docs/lab/engineering/rounds/round6/results/E-NN/` result and manifest file the runner writes,
builds the registry (`registry.json`, schema `mg.r6.results_registry/1`) and renders the paper table (`registry.md`)
from it. `check` compares both committed files with a fresh build; `self-test` builds a synthetic root with every
outcome and plants every failure. `governance.r6_results_registry` runs `test` (self-test, then check). No C++ or CMake
product change; the Qt-free core is untouched.

## Technical Context

**Language/Version**: Python 3 (standard library only), run with `python -I` (constitution; experiments exception).
**Primary Dependencies**: scripts/experiments/freeze.py (entry parsing and hashes), run_experiment.py constants
(RESULTS, OUTCOMES).
**Storage**: JSON and Markdown files under docs/lab/engineering/rounds/round6/results/.
**Testing**: CTest `governance.r6_results_registry` (tests/governance/CMakeLists.txt).
**Target Platform**: Windows x64 dev machine and CI.
**Project Type**: research tooling (scripts, tests, docs).
**Constraints**: offline, 0 USD, no edits under docs/lab/paper/, deterministic output (no timestamps), LF files.
**Scale/Scope**: 42 entries today.

## Design

- `build(root)`: rows in entry order (FR-001/002), problems list (FR-004). Status: no folder or outcome not_run ->
  `not_run`; not_estimable -> `not_estimable`; support/null/contrary -> `run`.
- `render_md(registry)`: one table of all rows (FR-005), plus a problems section when any.
- `write(root)`, `check(root)` (FR-006: file equality, then a row-level diff naming missing entries and changed
  outcomes against the committed registry.json).
- `self_test()`: temporary root with a small experiments file (6 entries) and synthetic results: support, null,
  contrary, not_estimable, not_run, and one without a folder; then plants: removed row, changed outcome, wrong entry
  hash, unknown entry folder, missing manifest (FR-007).
- CLI: `python -I scripts/experiments/evidence.py results write|check|self-test|test`.
- docs/lab/engineering/rounds/round6/results/README.md: what the folder holds and the commands.

## Constitution Check

- Python only in scripts/experiments (owner rule; experiments and paper-evidence pipeline), `python -I`. PASS
- No product code; Qt-free core untouched. PASS
- Offline, 0 USD, no paper edit. PASS
- Test-first: the governance test is written before evidence.py exists (red). PASS

## Project Structure

```text
specs/679-mg-679-evidence-bridge-to-the-paper/ (plan.md, research.md, data-model.md, quickstart.md, contracts/, checklists/, tasks.md)
scripts/experiments/evidence.py (new), scripts/experiments/README.md (one row)
docs/lab/engineering/rounds/round6/results/README.md, registry.json, registry.md (new)
tests/governance/CMakeLists.txt (registration)
```

## Assumptions

- A1: A new file evidence.py is clearly needed (the prompt names it; no existing file owns the registry); kept short.
- A2: corpus-census.json (an existing file in results/) is not an experiment result and is ignored (only `E-NN`
  folders are read).
- A3: Titles are the bold line after the `## Exx` heading; claims are the "Claims and reasons" field.
- A4: Numbers are copied as JSON values from result.json (no rounding); the table prints them with Python `repr` of the
  JSON value.

## Known issues

- FR-008 (offline, no paper edit) holds by construction: evidence.py opens no network and writes only under results/ (analyze A1).
