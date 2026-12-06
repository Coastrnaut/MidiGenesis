# Implementation Plan: MG-753 quantisation guard checks onsets only (MG-885)

**Branch**: `feat/mg-885-785-seam-chain` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/885-mg-885-mg-753-quantisation-guard-checks-onsets-only/spec.md`

## Summary

The MG-753 cadence checker gains a quantisation-guard version option (default 1, unchanged). Version 2 judges voice
notes by onset only, after the theory-definitions version 2 `pre/1` onset snap (inclusive PPQ/16 window around PPQ/4 and
PPQ/6 grid points); version 2 reports carry `quantisation_guard: "v2_onset_pre1"`. One public snap helper serves this
guard and MG-877. The seam metrics select version 2 and add `cadence_quantisation_guard` to the seam report. The freeze
record gains seam deviation 2 (owner-approved 2026-12-06), and the freeze check gains two self-test cases (51 -> 53).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), CMake script mode for the governance check

**Primary Dependencies**: mg_core only (theory, analysis); no Qt, no network

**Storage**: N/A (reports are JSON produced in memory; freeze record is a committed JSON file)

**Testing**: CTest: `core.r6_theory_cadence_checker`, `core.r6_theory_cadence_modes`, `core.r6_theory_chord_labeller`,
`core.r6_seam_metrics`, `governance.r6_seam_contract_frozen`

**Target Platform**: Windows x64 (Release Ninja agent preset)

**Project Type**: library (Qt-free core) plus governance script

**Performance Goals**: the guard stays O(notes); no measurable change

**Constraints**: version 1 report bytes unchanged; frozen seam code map changes only through deviation 2

**Scale/Scope**: 3 source files (checkers_harmony.h/.cpp, metric_seam.cpp), 2 test programs, freeze record,
seam contract, governance script and its CMake pass expression, MG-756 dispositions

## Constitution Check

- I Native Windows toolchain: MSVC + CMake only. PASS.
- II Local-first, offline, deterministic core: pure deterministic function in mg_core, no Qt or network. PASS.
- III Modular engines: the boundary-aware engines never call the checker (held-out guard unchanged). PASS.
- IV Verified MIDI correctness: guard reads ticks only; planted fixtures cover snap window edges. PASS.
- V Test-first, evidence-backed: new cases in existing CTest programs, freeze self-tests. PASS.
- VI Honest measurable quality: the guard record states which rule ran; v1 evidence untouched. PASS.
- VII Provenance: deviation 2 records reason, E17 reference and owner approval. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/885-mg-885-mg-753-quantisation-guard-checks-onsets-only/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/quantisation-guard.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/theory/checkers_harmony.h   # QuantisationGuard option, pre/1 snap helper declaration
src/theory/checkers_harmony.cpp                 # guard versions, snap helper, report field (v2 only)
src/analysis/metric_seam.cpp                    # selects the v2 guard, writes cadence_quantisation_guard
tests/r6/theory/cadence/cadence_checker_check.cpp  # planted fixtures, snap edges, v1 byte identity
tests/r6/seams/seam_metrics_check.cpp           # 24 R6-004 songs in scope under v2, seam report field
tests/r6/seams/seam_contract_frozen.cmake       # deviation 2 self-tests
tests/governance/CMakeLists.txt                 # pass expression 53 self-test cases
docs/lab/engineering/rounds/round6/contracts/seam-metrics.md and seam-metrics.frozen.json
specs/885-*/mg756-b2-disposition.md            # B2 fixed (the MG-756 folder is gated; an MG-756 amendment needs a ledger note)
```

**Structure Decision**: existing files only; no new source file (the snap helper lives with the checker that uses it).

## Complexity Tracking

None.
