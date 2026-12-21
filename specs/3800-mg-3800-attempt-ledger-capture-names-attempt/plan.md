# Implementation Plan: An egress capture names the attempt it observed

**Branch**: `feat/g-privacy-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/3800-mg-3800-attempt-ledger-capture-names-attempt/spec.md`

## Summary

`mg_evidence attempt-ledger append` checks four names in the capture against the attempt being recorded, and checks the
capture's hash against the lines already in the ledger. The capture format gets version 2. The ledger line stays as it is.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new (standard library, the JSON reader of the core)

**Storage**: the existing append-only ledger file of a run folder

**Testing**: CTest scripts that start `mg_evidence` on planted files

**Target Platform**: Windows x64 (record); Linux and macOS development

**Project Type**: command line tool

**Performance Goals**: none

**Constraints**: nothing is written on a refusal; no network

**Scale/Scope**: 1 changed source file, its header, 2 new test scripts, 1 test script with new planted captures

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: C++ and CMake only |
| II Offline, deterministic core | Pass: the core is not changed; the tool stays Qt-free |
| III Optional integrations | Pass: no provider, no key |
| V Honest verification | Pass: planted captures, named as such; each test is shown to fail |
| VI No unsupported claims | Pass: the spec says that a hand-edited capture is not detected |
| VII Provenance and privacy | Pass: names of runs and cells only |

After Phase 1: unchanged.

## Project Structure

```text
specs/3800-mg-3800-attempt-ledger-capture-names-attempt/
  spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, analysis.md
  contracts/capture.md, checklists/requirements.md, checklists/ledger.md
tools/evidence/attempt_ledger.cpp, .h           the two checks, capture version 2
tests/evidence/g005/capture_names.cmake         AC-1
tests/evidence/g005/capture_once.cmake          AC-2
tests/evidence/g005/network_claim.cmake         planted captures of MG-1325 gain the four names
tests/evidence/CMakeLists.txt                   two named registrations
tests/governance/gate_core_step/core-step-dropped-tests.tsv   two rows
```

**Structure Decision**: the checks go beside the existing capture check; no new source file.

## Complexity Tracking

None.
