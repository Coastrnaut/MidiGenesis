# Implementation Plan: Experiment target card schema (MG-3626)

**Branch**: `speckit/f-scoring` (code on main: b960f0b50, 83f84a51d) | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3626-mg-3626-experiment-target-card-schema/spec.md`

## Summary

An optional `card` (`mg.card/1`) and hidden `guards` binding in `mg.experiment/1` fix the target of an experiment
before it runs. A new module `scripts/experiments/review/card.py` validates the card, checks the named terms against
the parent, refuses protection breaches before scoring and builds a report-only `card_outcome` per scored row. The
runner (`experiment.py`, reached by `midigenesis experiment` and the review stdio server) wires these checks in and
adds term values, points and changed edit fields to each row. Implemented before this plan; the plan records the built design.

## Technical Context

**Language/Version**: Python 3 (named experiment exception), `-I -B`

**Primary Dependencies**: review_evidence (canonical JSON and sha256 through `mg_evidence review-serve`), review_queue (review evidence signatures)

**Storage**: none beyond the run's `result.json`

**Testing**: CTest `core.experiment_card` (`scripts/experiments/review/tests/card_test.py`), plus `core.experiment_contract` for unchanged plans

**Target Platform**: Windows x64 of record

**Project Type**: experiment runner module

**Performance Goals**: card checks are constant per row

**Constraints**: offline; report-only labels (decisions 128, 136); 0.90 gate and eligibility untouched

**Scale/Scope**: one card per plan; two profiles with menus (funk, industrial)

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | Pass | Python only in the experiment exception; hashing in C++ `mg_evidence` |
| II Offline core | Pass | no network, mg_core untouched |
| III Modular | Pass | one new module card.py; runner calls it at three points |
| IV MIDI correctness | Pass | edit fields read from the review evidence, not guessed |
| V Proportionate verification | Pass | focused CTest plus product gate |
| VI Honest quality | Pass | labels report-only; open guards reported as open; register stated as not determinable |
| VII Privacy | Pass | synthetic values; hidden guard content bound by hash only |

Post-design re-check: all pass.

## Project Structure

### Documentation (this feature)

```text
specs/3626-mg-3626-experiment-target-card-schema/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/target-card.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
scripts/experiments/review/card.py                 # validate, check_terms, frozen_breach, lane_breach, outcome, editor_view, digest
scripts/experiments/review/experiment.py           # normalized -> card.validate; pre-scoring breaches; term_values, term_points, edit_fields, bundle_fields, key_status; card_outcome; card_sha256; card_refused empties shortlist
scripts/experiments/review/tests/card_test.py
tests/cli/CMakeLists.txt                           # core.experiment_card
docs/cli/README.md                                 # card paragraph in the experiment section
src/CMakeLists.txt                                 # card.py listed with the experiment scripts of mg_offline_experiment
```

**Structure Decision**: The card is a separate module so its rules can be reviewed by research alone; the runner keeps orchestration.

## Complexity Tracking

None.
