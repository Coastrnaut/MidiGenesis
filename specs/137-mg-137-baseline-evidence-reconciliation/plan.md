# Implementation Plan: MG-137 Baseline evidence reconciliation

**Branch**: `main` (spec dir `137-mg-137-baseline-evidence-reconciliation`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/137-mg-137-baseline-evidence-reconciliation/spec.md`

## Summary

Add a standard-library integrity checker that freezes the 136 round-1 ledger records as a committed
per-record SHA-256 digest (taken from snapshot 6de8bf2), verifies the live ledger against it (and
field-by-field against the snapshot when Git history is available), re-hashes every evidence file
the historical records cite, and generates a Markdown + JSON reconciliation report (counts, blocked
features with owner actions, superseded scope, real-validation sub-gates, active ID range). Register
it as CTest `governance.baseline_integrity` with a negative-path unittest, then record a fresh native
regression gate under MG-137 only.

## Technical Context

**Language/Version**: Python 3.12 standard library (development governance tooling, run with `python -I`); C++20/MSVC build unchanged

**Primary Dependencies**: none beyond the standard library and `git` (optional, for snapshot comparison)

**Storage**: committed JSON files under `.autonomy/baseline/`; Markdown report under `docs/`

**Testing**: `unittest` registered in CTest (`governance.baseline_integrity`, `governance.baseline_negative`)

**Target Platform**: Windows 11 x64 development host (stdlib script is portable)

**Project Type**: governance tooling inside the existing library + CLI + desktop repository

**Performance Goals**: full check including ~2,000 evidence-file hashes completes in under 30 s (FR-009)

**Constraints**: never writes to historical ledger records; no network; deterministic report output

**Scale/Scope**: 136 historical records, their cited logs/manifests/real-validation evidence

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I Native Windows | regression gate uses MSVC presets; tooling is dev-only | PASS |
| II Offline core | no core or Qt change | PASS |
| V Test-first evidence | negative-path test written and failing before the checker exists | PASS (planned) |
| VI Honest results | historical passes are verified, never re-recorded; report states holds verbatim | PASS |
| VII Provenance | evidence hashes re-verified; nothing removed | PASS |

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/137-mg-137-baseline-evidence-reconciliation/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/baseline-check-cli.md
├── checklists/requirements.md
└── tasks.md
```

### Source Code (repository root)

```text
scripts/baseline_check.py                    # freeze | check | report
tests/scripts/test_baseline_check.py         # unittest incl. negative paths (temp copies)
tests/CMakeLists.txt                         # governance.baseline_integrity, governance.baseline_negative
.autonomy/baseline/round1-records.json       # frozen digest (generated once from 6de8bf2)
.autonomy/baseline/reconciliation.json       # generated report data
docs/round2-baseline.md                      # generated report
```

**Structure Decision**: extends the existing `scripts/` governance tooling next to `ledger.py`; no new top-level project.

## Complexity Tracking

No violations.
