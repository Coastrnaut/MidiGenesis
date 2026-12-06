# Implementation Plan: Multiplicity registry with claim-reason families

**Branch**: `feat/mg-708-722-stats-validity` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: specs/709-mg-709-multiplicity-registry-with-claim-reason-families/spec.md (MG-709, R6-123)

## Summary

The registry is built where the entries are read: `scripts/experiments/freeze.py` gains `registry(entries)`,
`entry_family_problems(entry)` (the freeze-time refusals) and `result_p_problems(result, entry, registry)` (the
result-time refusals). `freeze.py --write` writes `scripts/experiments/multiplicity_registry.json` and records
`multiplicity_registry {path, sha256, deviations}` in frozen.json; `--check` regenerates and compares. The runner's
`validate()` in run_experiment.py calls `freeze.result_p_problems` (no statistics import, no Holm call; the existing
raw-p test keeps holding). `scripts/experiments/stats.py` gains the one `bh()` and `adjust_families(registry, raw_p)`
(Holm per confirmatory family through the existing `holm()`, BH per exploratory family). One test file
`tests/r6/stats/test_multiplicity.py` with three parts backs the three ctests. Planted runner fixtures gain the
`Claim reasons it may move` field so they keep freezing under the new rules.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I`; CMake for ctest registration
**Primary Dependencies**: freeze.py (entry reader), stats.py (holm), run_experiment.py (validate)
**Storage**: generated `scripts/experiments/multiplicity_registry.json`; `scripts/experiments/frozen.json` record
**Testing**: governance.r6_multiplicity_registry | _unregistered_refused | _claim_families (tests/governance/CMakeLists.txt)
**Target Platform**: Windows x64, any Python 3.10+
**Project Type**: experiment pipeline scripts
**Performance Goals**: each test part under 60 s
**Constraints**: offline; runner never imports stats; freeze.py uses stats only for the power gate; one Holm, one BH
**Scale/Scope**: 42 entries, 17 contrast entries, 16 claim-reason families today

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | experiments exception (Python); ctest registration |
| II Offline deterministic | PASS | pure functions; sorted JSON |
| III Modular | PASS | one Holm, one BH, one registry builder |
| V Test-first | PASS | planted roots and reference examples first |
| VI Honest quality | PASS | raw p only in entries; not-run members listed at p = 1 |
| VII Provenance | PASS | registry generated and hashed; deviations recorded |

Post-design re-check: PASS.

## Project Structure

```text
scripts/experiments/freeze.py               (+ registry, entry_family_problems, result_p_problems, write/check)
scripts/experiments/stats.py                (+ bh, adjust_families)
scripts/experiments/run_experiment.py       (validate: + freeze.result_p_problems)
scripts/experiments/multiplicity_registry.json  (generated)
scripts/experiments/frozen.json             (+ multiplicity_registry record)
tests/r6/stats/test_multiplicity.py         (new; --part registry|unregistered|claim_families)
tests/r6/runner/fixtures/entries.md         (+ moves field)
tests/governance/CMakeLists.txt             (3 tests)
```
