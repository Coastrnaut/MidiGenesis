# Implementation Plan: MG-3622 · F15 Independent score audit

**Branch**: `speckit/f-catalogue-b` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

scripts/experiments/review/score_audit.py is a second, independent calculation of the CHART and MIDI scores reported
by `midigenesis suggest --json`: written-out weight tables, composite and coverage, strict goal and gain tests, the
CHART-to-MIDI relation, an own Standard MIDI File reader and seven recomputed terms. It emits mg.score.audit/1 and
exits 3 on disagreement. scripts/experiments/review/tests/score_audit_test.py (ctest cli.score_audit) checks the edges,
the tables, funk-002 end to end, the command-line form and three planted disagreements. Built and gated in
20261217T051341Z; the clarification adds the industrial table check (done in score_audit_test.py).

## Technical Context

**Language/Version**: Python 3 (experiment pipeline exception, `python -I -B`), standard library only
**Primary Dependencies**: the `midigenesis` CLI (midi-export, suggest) for the end-to-end case
**Storage**: temporary folder; no files written to the repository
**Testing**: CTest cli.score_audit (exit status decides; prints "score_audit_test: OK")
**Target Platform**: Windows x64 of record; any platform with MG_EXPERIMENT_PYTHON
**Project Type**: verification tool
**Performance Goals**: seconds
**Constraints**: never import the product scorer; never change official scoring; tolerance 1e-12
**Scale/Scope**: one fixture end to end, 3 profiles' tables, 7 recomputed terms

## Constitution Check

| Principle | Verdict |
|---|---|
| I Native toolchains | Pass: Python only inside scripts/experiments (named exception). |
| II Offline, deterministic core | Pass: offline, deterministic, core unchanged. |
| III Modular engines | Pass: uses the public CLI only. |
| IV Verified MIDI correctness | Pass: an independent reader reads the exported MIDI. |
| V Proportionate verification | Pass: one small test. |
| VI Honest quality | Pass: the relation is marked as one source of evidence; strict edges; no rounding hides a miss. |
| VII Provenance and privacy | Pass: committed fixture only; hashes recorded. |

Post-design re-check: unchanged.

## Project Structure

```text
scripts/experiments/review/score_audit.py             audit (tables, composite, strict tests, relation, SMF reader, terms, record, CLI)
scripts/experiments/review/tests/score_audit_test.py  test
tests/cli/CMakeLists.txt                              cli.score_audit registration
tests/fixtures/chart/funk-002.mgchart                 selected fixture
```

## Complexity Tracking

None.
