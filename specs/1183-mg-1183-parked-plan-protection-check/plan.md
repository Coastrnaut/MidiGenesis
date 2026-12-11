# Implementation Plan: Parked plan protection check

**Branch**: `round8/specs` (spec folder `specs/1183-mg-1183-parked-plan-protection-check`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1183-mg-1183-parked-plan-protection-check/spec.md`

## Summary

A guard only. Add `tests/docs/parked_plan/protected.tsv`, `delivery-set.txt` and `unparked.tsv`, and a Qt-free
`mg_repo_check parked-plan` subcommand that (1) refuses any wave or disposition list row giving a protected source, or a
parent folder of one, a retire, merge, move or archive disposition; (2) requires every protected path to exist, commit
3294afcef to be reachable with steer section 11 readable, and the DV handles present in backlog.md; (3) requires every
parked-phase ledger feature's spec folder and every delivery-set path to stay on the list. CTests
`docs.parked_plan_protected` and `docs.parked_plan_protected_negative`. Nothing is moved, renamed, archived or deleted.

## Technical Context

**Language/Version**: C++20 in `mg_repo_check` (standard library plus the existing git-object reader used by repo_check, no regex)

**Primary Dependencies**: MG-1099 amendment 002 (`specs/1099-.../amendments/002.md`, present); MG-1125 wave list format; `.autonomy/ledger.json` phase field

**Storage**: `tests/docs/parked_plan/{protected.tsv, delivery-set.txt, unparked.tsv, planted/}`

**Testing**: `docs.parked_plan_protected`, `docs.parked_plan_protected_negative` (docs suite, build-independent label)

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: governance check

**Performance Goals**: under 10 s

**Constraints**: FR-008 (no file moved or deleted; no gated spec folder edited); FR-009 no regex; reads only tracked files and git objects, never `out/r6-holdout`

**Scale/Scope**: about 30 protected rows (steer source, backlog.md, amendment 002, spec folders of MG-1086, 1099, 1100, 1112..1126, 1171..1183)

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++ subcommand |
| V Test-first evidence | PASS | three planted negative cases |
| VII Provenance | PASS | guard preserves records; nothing removed |

## Project Structure

```text
specs/1183-mg-1183-parked-plan-protection-check/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/parked-plan-check.md
└── tasks.md

tools/repo_check/checks/parked_plan.cpp
tests/docs/parked_plan/{protected.tsv, delivery-set.txt, unparked.tsv, parked_plan.cmake, planted/}
tests/governance/r8/repo_check_subcommands.txt (adds `parked-plan`)
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/parked-plan-check.md](contracts/parked-plan-check.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
