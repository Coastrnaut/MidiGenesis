# Implementation Plan: DAW sandbox and writer receipt

**Branch**: `feat/mg-3608-audibility` (F27 group branch; spec folder `specs/1156-mg-1156-daw-sandbox-and-writer-receipt`) |
**Date**: 2026-12-16 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1156-mg-1156-daw-sandbox-and-writer-receipt/spec.md`; owner decision 115
(programme item F27 maps here with MG-1091).

## Summary

Add one scripted REAPER sandbox run that writes a receipt naming the host build, script hash, input and output hashes and
the role of each output (`host` or `writer`) (R1), a repository check that validates the newest receipt and is NOT RUN
without one (R2), and a fixture step that writes the RP-218 fixtures F01-F12 and proves each defining property with the
independent SMF reader (R3). CTest never starts REAPER.

## Technical Context

**Language/Version**: C++20 (`tools/repo_check`, `tests/daw`), CMake 3.25 script mode (`cmake/owner`), REAPER Lua host
script (`tools/daw/reaper_import_check.lua`, allowed by the 2026-12-12 owner amendment)

**Primary Dependencies**: MG-1088 (report schema 2), MG-1142 (NOT RUN as exit 77), MG-865 (`cmake/owner/reaper_import.cmake`),
MG-861 independent SMF reader (`tests/oracles/fileformat/smf.cpp`)

**Storage**: run folders under an operator-named sandbox root (never in git); receipts `receipt.json`

**Testing**: `daw.sandbox_receipt` (operator root or NOT RUN), `daw.sandbox_receipt_planted`, `daw.sandbox_runner_planted`
(stand-in program, no REAPER), `daw.rp218_fixtures`

**Target Platform**: Windows x64 host of record for the REAPER run; the checks run on every CI platform

**Project Type**: owner tool (CMake script) plus repository check plus test fixtures

**Performance Goals**: receipt check under 2 s; fixture step under 5 s

**Constraints**: no REAPER search or install; no network; nothing written outside the run folder; the user's REAPER
settings are never opened or written; only names, sizes and times are listed (`-cfgfile` names a scratch file in the run folder); no project is saved

**Scale/Scope**: one run folder per run; 12 fixtures

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | CMake and C++ only; REAPER Lua is the named owner exception |
| II Offline, deterministic core | PASS | no network; mg_core untouched |
| IV Verified MIDI correctness | PASS | fixtures checked by the independent SMF reader |
| V Proportionate verification | PASS | planted receipts; host run stays an operator step |
| VI Honest claims | PASS | writer outputs labelled `export_not_host`; no host claim without a valid receipt |
| VII Provenance and privacy | PASS | hashes, not contents; user profile never read |

## Project Structure

### Documentation (this feature)

```text
specs/1156-mg-1156-daw-sandbox-and-writer-receipt/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/sandbox-receipt.md
└── tasks.md
```

### Source Code (repository root)

```text
cmake/owner/reaper_sandbox.cmake          (new: run folder, scratch config, inputs, receipt)
cmake/owner/reaper_import.cmake           (CFGFILE option; third job column = input sha256)
tools/daw/reaper_import_check.lua         (echo input_sha256 into each report)
tools/repo_check/checks/daw_sandbox.cpp   (new: daw-sandbox-receipt check and planted self-test)
tests/daw/rp218_fixtures.cpp              (new: F01-F12 writer and oracle property check)
tests/daw/CMakeLists.txt                  (daw.rp218_fixtures)
tests/repo_check/batches/mg-1156.cmake    (daw.sandbox_receipt, daw.sandbox_receipt_planted)
```

**Structure Decision**: the receipt check sits beside the other DAW report checks in `mg_repo_check`; the runner beside
`reaper_import.cmake`, which it calls instead of starting REAPER a second way.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/sandbox-receipt.md](contracts/sandbox-receipt.md),
[quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
