# Implementation Plan: Experiment audibility guard (MG-3627)

**Branch**: `speckit/f-scoring` (code on main: 857ae5b1a, 8408dde6b) | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3627-mg-3627-experiment-audibility-guard/spec.md`

## Summary

After ranking, the experiment runner checks every shortlisted choice for notes softer than the parent's lane minimum
and asks MG-3608's product command `studio audibility check` (src/cli/studio/studio_audibility.cpp, receipts judged by
src/analysis/audibility.cpp) whether each such cell has a passing receipt on the pinned setup. A choice with any
refused cell leaves the shortlist, and its `audibility` record names the refused cells. With a decision 140 key map the
runner also refuses newly silent or unprobed notes unless MG-3608 key receipts clear them. Implemented before this
plan; the plan records the built design.

## Technical Context

**Language/Version**: Python 3 (experiment exception) calling the C++ `midigenesis_studio_core` binary

**Primary Dependencies**: MG-3608 `studio audibility check` (JSON result: outcome, new_low_notes, proven, refused, cells, invalid_receipts, notes); score_audit.read_smf; review_evidence.silent_with_receipts

**Storage**: receipts folder and pinned setup in the local plan workspace; per-row `audibility` and `silent` records in `result.json`

**Testing**: CTest `core.experiment_audibility_guard` (synthetic SMF; the studio call is stubbed with its documented result shape); MG-3608's `cli.audibility` and `analysis.audibility_*` cover the command

**Target Platform**: Windows x64 of record

**Project Type**: experiment runner guard over a product CLI command

**Performance Goals**: one check call per shortlisted choice (at most 3), 120 s timeout each

**Constraints**: offline, local only (refused for remote requests); never renders audio or starts REAPER; never credits a cell without a passing receipt

**Scale/Scope**: up to 3 shortlisted choices per run

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | Pass | receipts judged in C++; Python only orchestrates in the experiment exception |
| II Offline core | Pass | no network; REAPER not needed by the build, tests or gates |
| III Modular | Pass | guard calls the product command; it does not reimplement receipt rules |
| IV MIDI correctness | Pass | low notes read from the exact candidate and parent MIDI |
| V Proportionate verification | Pass | focused CTest plus MG-3608's tests |
| VI Honest quality | Pass | unproven audibility stays refused; no listening claimed |
| VII Privacy | Pass | receipts and setups stay outside the repo; tests synthetic |

Post-design re-check: all pass.

## Project Structure

### Documentation (this feature)

```text
specs/3627-mg-3627-experiment-audibility-guard/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/audibility-guard.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
scripts/experiments/review/experiment.py      # low_notes, audibility_guard, keymap_report; shortlist filter in run(); "audibility", "keymap" plan keys
scripts/experiments/review/review_evidence.py # silent_with_receipts (decision 140, used by keymap_report)
scripts/experiments/review/tests/audibility_guard_test.py
tests/cli/CMakeLists.txt                      # core.experiment_audibility_guard
docs/cli/README.md                            # audibility paragraph in the experiment section
src/cli/studio/studio_audibility.cpp          # MG-3608 `studio audibility check` (dependency, unchanged here)
```

**Structure Decision**: The guard lives in the runner next to the shortlist; receipt rules stay in the MG-3608 product command.

## Complexity Tracking

None.
