# Implementation Plan: Supplied comparison protocol (MG-3625, F18)

**Branch**: `speckit/f-scoring` (code on main: 4a0ba60c0) | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3625-mg-3625-mgchart-supplied-comparison-protocol/spec.md`

## Summary

Extend the experiment runner (`scripts/experiments/review/experiment.py`, reached through `midigenesis experiment`
and the review stdio server) so that unknown conditions stay unresolved, unresolved controls block a recommendation,
optional linked `groups` are judged as a whole, and a bound `original` adds two separate 10A records per eligible row.
Schemas `mg.experiment/1` and `mg.experiment.result/1` keep every field. Implemented before this plan; the plan
records the built design.

## Technical Context

**Language/Version**: Python 3 (experiment exception folder `scripts/experiments/`), invoked with `-I -B`

**Primary Dependencies**: review_queue (binding, eligibility), review_evidence (hashing through `mg_evidence review-serve`)

**Storage**: run folder in the plan's workspace (`result.json`, written once per state)

**Testing**: CTest `core.experiment_contract` (`scripts/experiments/review/tests/test_experiment.py` contract mode, synthetic rows); private replays in `exercise()` outside CTest

**Target Platform**: Windows x64 of record (CTest registered under `WIN32`)

**Project Type**: CLI-driven experiment runner

**Performance Goals**: Unchanged; group and 10A checks are linear in rows

**Constraints**: Offline, local files only; no automatic adoption; schema additive only

**Scale/Scope**: Up to 200 rows per plan (deep mode), at most 64 groups

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | Pass | Python only in the named experiment exception; hashing via C++ `mg_evidence` |
| II Offline core | Pass | No network; mg_core untouched |
| III Modular | Pass | Changes confined to experiment.py; doc line in docs/cli/README.md |
| IV MIDI correctness | Pass | Final pairs identified by exact source and MIDI hashes |
| V Proportionate verification | Pass | Focused contract test plus the product gate |
| VI Honest quality | Pass | Unknown stays unknown; ties and refusals kept distinct; no sum of deltas |
| VII Privacy | Pass | CTest uses synthetic rows; private replays stay outside the repo |

Post-design re-check: all pass.

## Project Structure

### Documentation (this feature)

```text
specs/3625-mg-3625-mgchart-supplied-comparison-protocol/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/experiment-protocol.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
scripts/experiments/review/experiment.py     # conditions, check_groups, group_results, record, link_records; run() wiring; "groups" allowed key
scripts/experiments/review/review_queue.py   # binding (stale input refusal), eligible (lost metric) - reused
scripts/experiments/review/tests/test_experiment.py  # f18() in contract mode
docs/cli/README.md                           # plan reference paragraph
tests/cli/CMakeLists.txt                     # core.experiment_contract (existing registration)
```

**Structure Decision**: The runner already owns plan validation and decisions; F18 adds pure helper functions next to
`observed` and `choose` and wires them into `run`.

## Complexity Tracking

None.
