# Implementation Plan: MG-2778 macOS deployment target in the macos-base preset (extends MG-983)

**Branch**: `feat/r7-g113-build` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2778-mg-2778-extends-mg-983-linux-configure-build-and-test-presets-gcc-an/spec.md`

## Summary

`CMakePresets.json` already sets `CMAKE_OSX_DEPLOYMENT_TARGET` 26.0 in the hidden `macos-base` preset. This feature adds
the missing proof: one CMake script, `tests/governance/portability/macos_deployment_target_test.cmake`, run twice with
`-DPART=ac01` (the value: present, dotted version, major >= 26, named in the description) and `-DPART=ac02` (the reach:
every macOS preset inherits `macos-base` and sets nothing of its own; no Windows, Linux or gate preset sets it). Each
part first builds its planted copies from the parsed repository file with `string(JSON ... SET/REMOVE)` in its scratch
folder and requires every one to be refused, then checks the real file. Registered as CTest `backlog.r8_505.ac01` and
`backlog.r8_505.ac02` in `tests/governance/CMakeLists.txt` with the governance label.

## Technical Context

**Language/Version**: CMake 3.25+ script mode (`cmake -P`), `string(JSON)`

**Primary Dependencies**: none (no build target, no download)

**Storage**: reads `CMakePresets.json`; writes planted copies under `<build>/governance/backlog.r8_505.acNN/`

**Testing**: CTest, PASS_REGULAR_EXPRESSION on one summary line per part, FAIL_REGULAR_EXPRESSION `(^|\n)FAIL `

**Target Platform**: every host (build-independent; runs in the Windows Release suite, Linux and macOS CI)

**Project Type**: repository governance check

**Performance Goals**: under 5 s per part

**Constraints**: first line `cmake_minimum_required(VERSION 3.25)`; no change to `CMakePresets.json`; Windows outputs
byte-identical (no product file touched)

**Scale/Scope**: 19 configure presets today; 4 planted copies for ac01, 4 for ac02

## Constitution Check

- I Native toolchains: Windows stays the platform of record; the check only reads a file. PASS
- II Local-first, deterministic core: no core change, no network. PASS
- V Proportionate, honest verification: planted copies prove the check can fail; summary counts are printed. PASS
- VII Provenance: source docs/lab/macos.md:243 (MAC-PKG-001) cited in the script header. PASS
- Workflow: rule-8 id, full Spec Kit, focused diff. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2778-mg-2778-extends-mg-983-linux-configure-build-and-test-presets-gcc-an/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/deployment-target-check.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/governance/portability/macos_deployment_target_test.cmake   # new: the check, PART=ac01|ac02
tests/governance/CMakeLists.txt                                   # 2 tests registered (one foreach block)
```

**Structure Decision**: one script beside the MG-983 checks (`linux_presets_test.cmake`) so the preset checks live
together; one registration block in the governance list, like `backlog.r8_492.ac01`.

## Complexity Tracking

None.
