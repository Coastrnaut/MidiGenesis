# Implementation Plan: Round 6 power recheck (RP-175)

**Branch**: `research/paper` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-175-r6-power-recheck/spec.md`

## Summary

A standalone, standard-library Python script (`docs/lab/round6/tools/power_recheck.py`) encodes, for each of the
18 contrast and 3 reanalysis entries of `docs/lab/round6/experiments-r6.md`, the registered design (n, test, alpha,
sidedness, assumed effect and source) and recomputes power or MDE at the family and round-level Holm worst case by
exact enumeration (binomial, McNemar, signed-rank null) or fixed-seed simulation (signed-rank and t power, AUC,
bootstrap non-inferiority, Holm step-down). It prints one deterministic JSON document. The research write-up
`docs/lab/round6/power-recheck.md` holds the per-entry table, flags, generator-level fixes, the E63 margin check and
the round-level Holm implication.

## Technical Context

**Language/Version**: Python 3 run as `python -I` (standard library only)
**Primary Dependencies**: none (math, random, json, statistics)
**Storage**: none; output to stdout only
**Testing**: two runs compared byte for byte; entry coverage asserted inside the script against the index of
experiments-r6.md (read-only)
**Target Platform**: Windows 11 developer machine, offline
**Project Type**: research analysis script plus write-up (no product code)
**Performance Goals**: full run under 3 minutes
**Constraints**: no network, no credential files, fixed seeds (20261203 family), no edits to other round6 files
**Scale/Scope**: 21 entries, 1 E63 block, 1 Holm summary

## Constitution Check

- I Native Windows toolchain: no build change; PASS.
- II Offline deterministic core: offline, fixed seeds, no product change; PASS.
- V Evidence-backed delivery: every number reproducible from the script; PASS.
- VI Honest measurable quality: effects only from paper results or named as scenario values; no listening claims;
  PASS.
- VII Provenance and license: reads repository files only; no copied material; PASS.
- Research boundary (CLAUDE.md research section): no src/, CMake, tests, scripts/ or generator edits; PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-175-r6-power-recheck/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/output-schema.md
├── checklists/
├── tasks.md
└── status.md
```

### Source Code (repository root)

```text
docs/lab/round6/tools/power_recheck.py   # new standalone script
docs/lab/round6/power-recheck.md         # new write-up
```

**Structure Decision**: two new files in the round6 research area; no existing file is changed.

## Complexity Tracking

None.
