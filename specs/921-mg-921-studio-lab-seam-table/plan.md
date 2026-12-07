# Implementation Plan: `studio lab seam-table` (MG-921)

**Branch**: `feat/mg-920-923-analysis-outputs` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

E17's per-(plan, seed, mode) record is ported to src/analysis/seam_table.cpp (`seamTableRecord`): the SMF bytes the
snapshot route writes (V3 export, overlap rewrites counted), the seam report of the scored and the default user
realisation, boundary rows with the SMF density cross-check (reusing the MG-920 SMF view and e17 `bar_of`), the
realisation and identity checks, the registry metrics, the C14 MG-766 null and e17 `seed_values` (CPython sum). A new
command file realises the plan in process per seed with the workspace legacy reader (the same call `studio snapshot`
makes) and prints the records. Equivalence: the unchanged e17 `realise`/`seed_values` run through the real studio on
development plans pin an oracle the CLI test compares with.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Python 3.12 (`python -I`) only for the oracle from unchanged e17
**Primary Dependencies**: mg_core (seam report, registry report, SMF export, SMF view, PySum), workspace legacy reader
(command file only), mg_studio_cli
**Storage**: none; oracle under tests/fixtures/r7/seam_table/
**Testing**: `core.r7_seam_table` and `core.r7_seam_table_mg766_null` (mg_core_tests on an inline plan compiled in
process, independent density count), `cli.r7_seam_table` (cmake -P: condition-9 key presence on real analyze/snapshot
output, snapshot sha256 identity, oracle comparison, determinism across runs and hosts, refusals)
**Target Platform**: Windows x64
**Project Type**: core analysis + CLI command
**Performance Goals**: two realisations and two seam reports per seed; a few seconds per development plan and seed
**Constraints**: Qt-free core; offline; no SMF written; no clock/host/path; frozen seam contract guard unchanged
**Scale/Scope**: about 300 lines C++, 350 lines of tests

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass |
| II Offline, deterministic core | pass: no network, clock or randomness beyond the seeded realisation |
| III Modular engines | pass: engines untouched; the seam contract files unchanged |
| IV Verified MIDI correctness | pass: SMF bytes as snapshot writes them, density from the bytes |
| V Test-first, evidence | pass: three CTests, oracle, equivalence log |
| VI Honest quality claims | pass: C14 null never false; sep1 difference reported |
| VII Provenance, privacy | pass |

Post-design re-check: unchanged (pass).

## Project Structure

```text
specs/921-mg-921-studio-lab-seam-table/  spec, plan, research, data-model, quickstart, equivalence, contracts/, checklists/, tasks
include/midigenesis/analysis/seam_table.h, src/analysis/seam_table.cpp
src/cli/studio_lab_seam_table.cpp; src/cli/studio_core.h, src/cli/studio_commands.cpp (registration)
tests/r7/analysis_outputs/seam_table_check.cpp, seam_table_cli.cmake (registered in analysis_outputs.cmake)
tests/fixtures/r7/seam_table/oracle.json
docs (generated): command catalog, studio action audit, studio client api block
```

**Structure Decision**: the record lives in src/analysis (not guarded by the seam-contract held-out check, which covers
engine, compiler and CLI sources); the CLI file only calls `seamTableRecord`, so the guard's allow list is unchanged.

## Complexity Tracking

None.
