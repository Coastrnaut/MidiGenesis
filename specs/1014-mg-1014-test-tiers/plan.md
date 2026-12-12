# Implementation Plan: Test tiers T0-T3 with full gate and extended presets (MG-1014)

**Branch**: `round8/mg-1011-1014-buildci` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1014-mg-1014-test-tiers/spec.md`

## Summary

Add a tier label map that gives every registered test one primary tier (gate by default), presets that select tiers
by label, a manifest and reconciliation script, and two planted checks (tier refusals; full gate versus fast run with
the gate's own known-flaky reporting). Membership is unchanged: gate equals today's full run, extended and release are
empty. No compile, link or workflow change. Implementation starts only after the lead reports MG-1007 done.

## Technical Context

**Language/Version**: CMake 3.25+ script and project code (CMake 4.x on the build host); JSON CMake presets v6+
**Primary Dependencies**: CTest (labels, `--show-only=json-v1`, `--repeat until-pass:2`), Ninja for planted projects
**Storage**: generated files under the build tree (`<build>/tiers/`), check work dirs under the test WORK folder
**Testing**: CTest script checks `build.tiers` and `build.tier_gate` (tests/build.cmake), `governance.r7_linux_presets`
and the other `^(governance|docs)\.` tests as regression
**Target Platform**: Windows x64 (record); scripts portable to Linux/macOS
**Project Type**: build and test infrastructure
**Performance Goals**: no timing goal (no timing samples in this feature)
**Constraints**: no membership change before X06 and the OD-R8-15 audit; no compile/link change; no workflow change;
no custody paths; token wrappers for every build and test
**Scale/Scope**: about 2,000 registered tests in the agent configuration; 12 new test presets

## Constitution Check

- I Native toolchains, Windows of record: no compile or link option changes; presets only add test filters. PASS
- II Local-first, offline: no network; paid runs are refused as tests. PASS
- III Modular engines: not affected. PASS
- IV MIDI correctness: not affected. PASS
- V Test-first: both checks are written first and fail before tests/tiers.cmake and the presets exist. PASS
- VI Honest quality: unavailable checks are disabled tests reported as not run, never passed; rerun-only passes go to
  known-flaky; SKIPPED is never a pass. PASS
- VII Provenance and privacy: manifests contain test names only; no custody path is read. PASS

Post-design re-check (after Phase 1): unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1014-mg-1014-test-tiers/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/tiers.md
└── tasks.md
```

### Source Code (repository root)

```text
tests/tiers.cmake                 # new: tier entries, unavailable declarations, deferred labelling and refusals
tests/CMakeLists.txt              # one include line, after windows_only.cmake
cmake/tier_manifest.cmake         # new: per-tier manifests and reconciliation (ctest --show-only=json-v1)
CMakePresets.json                 # tier test presets (agent-ninja, windows-msvc, windows-msvc-ninja)
tests/build.cmake                 # registers build.tiers and build.tier_gate
tests/cmake/tiers_test.cmake      # new: planted refusals + real-tree reconciliation
tests/cmake/tier_gate_test.cmake  # new: AC05 planted full gate vs fast, rerun-only pass via gate.cmake's parser; AC06
```

tests/cmake/MidiGenesisTestRunners.cmake stays untouched: runner tests are registered through add_test and are
labelled by the deferred tier pass like every other test (research R2).

**Structure Decision**: one include file for the map, one script for manifests, two check scripts; shared files follow
S4 (CMakePresets.json after MG-1008) and S7 (tests/CMakeLists.txt first in the order).

## Complexity Tracking

No constitution violations.
