# Implementation Plan: Build and generation timing tooling

**Branch**: `round8/mg-1005-1010-census` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1008-mg-1008-build-timing-tooling/spec.md`

## Summary

Extend the Round 6 build timing runner (CMake script) with Ninja/timing presets, `warm-rebuild`, `edit` (stale check),
`generate-sketch|variant|export` (output hashes) and a test-set map, and write a sample manifest
`<LABEL>.manifest.json` (schema `mg.timing_sample/1`) beside the unchanged report. Shared helpers (host id, token
probe, file hash, microsecond timestamps) go into `cmake/perf_runner_common.cmake`. One configure and one build preset
`timing-ninja-release` are added to `CMakePresets.json`. A new fixture test proves the behaviour on a planted
project; no product timing sample is taken (timing samples: after the window).

## Technical Context

**Language/Version**: CMake 3.25+ scripts (`cmake -P`)

**Primary Dependencies**: CMake, CTest; no compiler for the fixture (LANGUAGES NONE)

**Storage**: report and manifest JSON plus one log per step in `OUT_DIR`

**Testing**: CTest `governance.r8_build_timing_fixture` (new) and `governance.r6_perf_runner_cmake` (existing, unchanged)

**Target Platform**: Windows x64 (record), Linux and macOS (dev)

**Project Type**: build tooling scripts

**Performance Goals**: the fixture test finishes in well under its 600 s timeout; no product timing claim

**Constraints**: report fields and refusal texts unchanged (Round 6 parity); host name never written; token probe
never waits

**Scale/Scope**: about 150 added lines in build_timing.cmake, 60 in perf_runner_common.cmake, 2 presets, one driver

## Constitution Check

- I Native toolchains: CMake only, portable (no OS API). PASS
- II Offline/deterministic: no network; timing values are measurements, the manifest structure is deterministic. PASS
- III Modular: helpers in the shared include; presets inherit the Ninja preset. PASS
- V Test-first: fixture driver written before the runner changes (tasks). PASS
- VI Honest: stale samples fail; uncomparable samples are marked; no product samples during the paid window. PASS
- VII Privacy: host id is a hash; the host name is never written. PASS
- Scope: S4 first writer (two presets only); no ledger, no S11 edit. PASS

Post-design re-check: unchanged, all PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1008-mg-1008-build-timing-tooling/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/timing-runner.md
└── tasks.md
```

### Source Code (repository root)

```text
cmake/build_timing.cmake                       # steps, presets, manifest
cmake/perf_runner_common.cmake                 # pr_host_id, pr_token_probe, pr_mtime_us, pr_file_sha256
CMakePresets.json                              # timing-ninja-release (configure + build)
tests/governance/r8/build_timing_fixture.cmake # new driver (planted project copied into the build folder)
tests/repo_check/batches/r8-g2.cmake           # + governance.r8_build_timing_fixture
```

**Structure Decision**: extend the existing runner rather than add a second one, keeping its report stable.

## Complexity Tracking

No violations.
