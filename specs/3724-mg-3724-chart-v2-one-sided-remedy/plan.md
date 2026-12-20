# Implementation Plan: CHART remedy round 2 (MG-3724)

**Branch**: `feat/mg-3716-3718-v4-gates` | **Date**: 2026-12-19 (round 2) | **Spec**: [spec.md](spec.md)

## Summary

Owner decision 309, research chart2 §22. In `target check` the edit's graded part is recomputed after both songs are
scored: the family set is the parent's scored families (R1), hook_development and energy_arc are credited at
min(edit, parent) (R2), and the edit's CHART is that credited graded part times the gate. `target score` and the
parent's result are unchanged. The locked rules files are used as they are; the round-1 v2 rules files and their maker
(make_v2.py) are withdrawn. One §9 rerun with the round-1 scripts, adapted, reports the bars, the v1 165 identity and the
headroom count.

## Technical Context

- Language: C++20, Qt-free mg_core (src/analysis/v4_target.cpp). No new dependency, no rules-format change.
- Change point: `checkTarget` after `songJson` for v1 and v4: read both `families` arrays, compute the credited
  families, overwrite v4 `graded` and `chart` (chart = gate_value x credited graded), add `graded_own` (the edit's own
  single-song value) and `credited` (rule name and per-family own, parent, credited, capped). The verdict uses the
  credited CHART. `editGates` and `scoreTarget` unchanged.
- Tests: planted cases in tests/analysis/v4_target_check.cpp, case `credited`, ctest `analysis.chart_credited_families`
  (AC-3 a/b/c plus no-op identity). Existing target tests run as targeted tests.
- Rerun: binary copied to MidiGenesis-tmp/chart2/remedy2-<sha>/bin (with Qt DLLs, SHA256SUMS); scripts in
  remedy2-<sha>/scripts (run.py, analyse.py, v1_and_census.py, report.py adapted: rules = lock/ files, Rock from
  lock/unlocked; credited family rises; headroom). No rules folder (no rules files are needed).
- Docs: no reference page lists the check JSON keys; none to update.

## Constitution Check

- Qt-free core: the change is in mg_core only, no Qt. PASS.
- Offline, no Python in the product: experiment scripts stay in MidiGenesis-tmp, as round 1. PASS.
- Frozen records: lock/ files read only, SHA256SUMS verified before and after. PASS.
- Spec Kit: MG-3724 reworked in place (not gated). PASS.

## Project Structure

- src/analysis/v4_target.cpp (checkTarget)
- tests/analysis/v4_target_check.cpp, tests/analysis/CMakeLists.txt (one test)
- specs/3724-mg-3724-chart-v2-one-sided-remedy/ (this folder)

## Rerun design

- Rows: `target check ORIGINAL C0` and `target check C0 Cn` per parent, 4 worker processes, floor 1 (default).
- Analysis: round-1 bars and eligible sets; rises per family from the credited values; own rises of the two capped
  families reported separately; hook rows read as not measured with raw per-op counts.
- Identity: (a) `target check P P` for every parent: credited CHART equals the parent's CHART; (b) the parent columns of
  the C0 rows equal round 1's locked rows; (c) v1 165 single-song CHART equals lock/v1-check.json.
- Headroom from the v1 165 `target score` families; per-title values in remedy2-<sha>/out only.

## Phase 0 / 1

research.md (decisions), data-model.md (credited block), contracts/check-credited.md (JSON shape), quickstart.md.
