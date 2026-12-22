# Implementation Plan: MG-3074 cadence-goal harmony templates and ensemble asserted

**Branch**: `feat/r7-g056-evaluation` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3074-mg-3074-additions-mg-203-eng/spec.md`

## Summary

Add two test slots to the passed MG-203 lead-composer test: `harmonyTemplatesByRole` (an independent oracle table of
the eight narrative roles' chords and cadence goals, major and minor, 4- and 8-chord forms; modal key without
cadence) and `ensembleProfileMinusExclusions` (ensemble against `gen::genreProfiles()` roles minus exclusions,
user constraints, `orch.lead.no_roles`). No product code changes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: Qt 6 Test (test only); `mg_core` lead composer (`orch::planComposition`)

**Storage**: N/A

**Testing**: QtTest slots in `tests/unit/test_orch_lead_composer.cpp`, runner `mg_qt_tests`, CTest
`test_orch_lead_composer` (unchanged name)

**Target Platform**: Windows x64 (record), Linux and macOS CI

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: a few plans, well under a second

**Constraints**: offline (no provider in the RoleContext); no fixture, golden or metric change

**Scale/Scope**: two slots, about 130 lines

## Constitution Check

- I Native toolchains: Ninja agent preset. PASS
- II Local-first, deterministic: offline planner, default seed. PASS
- III Modular engines: none touched. PASS
- IV MIDI correctness: plans also compile (existing cases); the new cases read the plan document. PASS
- V Proportionate verification: oracle table plus two planted faults. PASS
- VI Honest quality: the table states the project's own templates; no quality claim. PASS
- VII Provenance/licence: original templates (MG-203). PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3074-mg-3074-additions-mg-203-eng/
├── plan.md
├── research.md
├── quickstart.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/unit/test_orch_lead_composer.cpp            # two new slots
src/orchestration/specialists/lead_composer.cpp   # read only
```

**Structure Decision**: extend the existing MG-203 test file; the MG-203 spec folder is gated and stays unchanged.

## Complexity Tracking

None.
