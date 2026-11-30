# Implementation Plan: MG-255 Generator discovery lab

**Branch**: `worktree-agent-a4396ff705c70cfd1` (spec dir `255-mg-255-generator-discovery-lab`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free discovery lab in `mg_core` (`midigenesis/generators/discovery_lab.h`, `src/generators/discovery_lab.cpp`):
parse a research brief (`midigenesis.lab.brief` v1), enumerate a deterministic candidate batch over registered
strategies (strategy x parameter sample x seed, budgeted), check each candidate (valid notes, identical re-run),
measure symbolic metrics (`analysis::computeSymbolicMetrics`), form objectives (explicit bands or MG-273
`objectivesFromCalibration`), rank with MG-274 `rankCandidates`, draw a diverse shortlist with the MG-253 descriptor,
and emit canonical JSON + Markdown reports. Reviews (`midigenesis.lab.review`) authorize promotion into an isolated
`docs/lab/promoted.json`. A Qt-free `lab_tool` (`run`, `check`, `selftest`) backs CTest `catalog.discovery_lab`
(5 committed cycles reproduced, promotions reproduce, >= 5 successful) and `catalog.discovery_lab_negative`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: `GeneratorRegistry`, `catalogFixtureContext`, `catalogFingerprint`, `semanticDescriptor`/`semanticDistance`, `analysis::computeSymbolicMetrics`, `calibrateMetrics(syntheticCalibrationSet())`, `objectivesFromCalibration`, `rankCandidates`, `findMetricSpec`, `Json`
**Storage**: `docs/lab/cycles/<id>/{brief.json, report.json, report.md, review.json}`, `docs/lab/promoted.json`
**Testing**: `catalog.discovery_lab` (check), `catalog.discovery_lab_negative` (selftest); both Qt-free, every preset
**Target Platform**: Windows 11 x64 Debug/Release/core-only Debug
**Performance Goals**: `check` < 5 min Release (5 cycles x <= 96 evaluations each + one calibration)
**Constraints**: no strategy/fixture/baseline change; no network/model/process/code loading; no edits to src/mcp, src/ai, src/evolution
**Scale/Scope**: bounds 256 evaluations, 32 strategies, 8 seeds, 8 samples, 6 targets, 16 bars, shortlist 5

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| II Offline deterministic core | lab in mg_core; seeded named streams; no I/O in the library except via the tool | PASS |
| III Generated code never loaded | inputs are closed-schema data; code-like keys refused (`lab.code_field`); promotion is data in an isolated file | PASS |
| V Test-first | red build of `lab_tool` before `discovery_lab.h` exists | PASS (planned) |
| VI Honest claims | measurements only, disclaimer in every report; unsuccessful cycles reported as such; reviewer labelled "not owner approval" | PASS |
| VII Provenance | S043/S044/S051 (generate-and-test lineage), S063 (no quality claims), S111 (via MG-274), S032 (via MG-253); no new sources | PASS |
| Historical gates | registry const; fixtures untouched; check verifies catalog fixture hashes unchanged after a lab run | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/generators/discovery_lab.h
src/generators/discovery_lab.cpp
tools/lab_tool.cpp                         # run BRIEF [--out-dir D] | check ROOT | selftest
tests/CMakeLists.txt                       # catalog.discovery_lab, catalog.discovery_lab_negative
docs/lab/README.md                         # lab method, isolation, how to run a cycle
docs/lab/cycles/c01..c05/                  # five documented cycles
docs/lab/promoted.json                     # isolated promoted presets
docs/research/round2-musical-intelligence.md  # feature notes
```

## Design

- `LabBrief {id, question, hypothesis, author, seed, bars, targets[], space{strategies[], category, role, samples, seeds[], maxStrategies}, budget}`; `LabTarget {metric, low, high, weight}` or `{calibratedStyle, metrics[]}` expanded at load.
- `runLabCycle(brief, reg) -> LabReport`: enumerate -> for each candidate run `reg.run(id, input, RandomStream(seed))` twice (stream as the catalog: registry substreams by id), validate notes, build single-track composition, compute symbolic metrics once per valid candidate, rank (`UnknownPolicy::Incomparable`, archiveSize 0), success = any objective vector all exactly 1, shortlist = rank order with semantic distance >= 0.20 to chosen ones, at most 5.
- Candidate id `<brief>-NNN` (enumeration index). Report JSON canonical (sorted keys, `Json::dump(1)`), Markdown generated from the same data.
- `LabReview {cycle, reviewer, decisions[{candidate, decision promote|reject, note}]}`; `promote(report, review) -> vector<PromotedPreset>`; errors `lab.not_reviewed`, `lab.not_shortlisted`, `lab.cycle_unsuccessful`, `lab.review_mismatch`.
- `reproducePreset(preset, reg)` re-runs and compares fingerprint.
- Errors `lab.*`: bad_json, bad_schema, bad_version, code_field, unknown_key, bad_id, unknown_metric, not_symbolic, insufficient_calibration, bad_target, unknown_strategy, disabled_strategy, empty_space, too_many_strategies, too_many_seeds, too_many_samples, too_many_targets, budget, bad_bars, plus the promotion codes.
- `check ROOT`: for each `docs/lab/cycles/*/brief.json` rerun, compare `report.json`/`report.md` bytes, validate review, recompute promotions and compare with `docs/lab/promoted.json` entries for that cycle, reproduce each preset, count successful cycles (>= 5 required), confirm the catalog fixture fingerprint of 3 sample strategies unchanged; print `lab check: N cycles reproduced, S successful, P promoted presets reproduced`.
- `selftest`: negative table (>= 12) + an oracle: Pareto/target membership recomputed from reported metric values for one cycle.

## Complexity Tracking

None.
