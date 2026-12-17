# Implementation Plan: Audibility receipts for low velocities (MG-3608)

**Branch**: `speckit/f-scoring` (code on main: 8c01278cd .. 8723a938f, b52b0ed6d) | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3608-mg-3608-audibility-receipts/spec.md` (gated; frozen; corrections in `amendments/`)

## Summary

A Qt-free analysis module (`include/midigenesis/analysis/audibility.h`, `src/analysis/audibility.cpp`) defines proof
cells, the measurement window (decision 138: attack .. attack + max(gate, 0.4 s)), EBU R128 momentary loudness, the
decision 110 verdict rule, content-addressed receipts and the candidate check. Five studio commands
(`studio audibility probe-cells | plan | receipt | check | check --keys`, src/cli/studio/studio_audibility.cpp) expose
it on the CLI only. A REAPER host script (`tools/daw/audibility_probe.lua`) renders each planned cell under an operator
permit and a lease and writes the raw measurement; builds and tests never need REAPER. Implemented before this plan; the
plan records the built design.

## Technical Context

**Language/Version**: C++20 (mg_core analysis, studio CLI); Lua inside REAPER (owner amendment 2026-12-12)

**Primary Dependencies**: mg_core MIDI reader, the in-tree JSON and sha256 helpers; no Qt, no network

**Storage**: working root (plan.json, jobs.tsv, jobs/<cell id>/, lease.lock, journal.jsonl), receipts folder
`receipts/<16 hex>/<sha256>.json`; all outside the repository

**Testing**: CTest `analysis.audibility_{organ_plateau, plateau_after_window, recorded_floor, receipt_stable, new_lows,
tail_window, key_cells}` (mg_core_tests audibility_check) and `cli.audibility` (cmake script with a simulated render)

**Target Platform**: Windows x64 of record; Linux and macOS build the same Qt-free code

**Project Type**: core analysis library plus CLI commands plus DAW host script

**Performance Goals**: receipt and check over a few hundred cells in seconds; render time is REAPER's

**Constraints**: offline; never pass what was not measured; never overwrite a receipt; permits minted only by the operator;
working root never inside `build/funk-coordination`

**Scale/Scope**: up to a few thousand cells per title list

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | Pass | C++/CMake; Lua only inside REAPER under the 2026-12-12 amendment |
| II Offline core | Pass | analysis is Qt-free and network-free (governance.qt_free_core) |
| III Modular | Pass | analysis module separate from the CLI; CLI-only parity (no MCP file tools) |
| IV MIDI correctness | Pass | cells from the exact candidate and parent notes, with controller context |
| V Proportionate verification | Pass | unit cases per acceptance scenario plus one CLI end-to-end test |
| VI Honest quality | Pass | `unavailable` whenever evidence is missing; no listening claimed |
| VII Privacy | Pass | private calibration files checked locally only (SC-005), never committed |

Post-design re-check: all pass.

## Project Structure

### Documentation (this feature)

```text
specs/3608-mg-3608-audibility-receipts/
├── spec.md (gated), plan.md, research.md, data-model.md, quickstart.md
├── contracts/audibility.md (from the gated feature; reused)
├── amendments/001.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/audibility.h   # cells, rule, WAV, measure, judge, receipts, newLows, probeCells, key receipts
src/analysis/audibility.cpp
src/cli/studio/studio_audibility.cpp        # probe-cells, plan, receipt, check, check --keys
src/cli/studio/studio_commands.cpp, studio_core.cpp/.h   # registration and usage
tools/daw/audibility_probe.lua              # REAPER host script
tests/analysis/audibility_check.cpp, tests/analysis/CMakeLists.txt
tests/cli/audibility.cmake, tests/cli/CMakeLists.txt
tests/cli/studio/parity/parity-map.json     # cli_only rows
docs/cli/README.md                          # command reference
```

**Structure Decision**: rules live once in the Qt-free core; the CLI is a thin file-handling shell; REAPER only renders.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Lua host script | REAPER renders only from inside its own scripting host | manual rendering is not reproducible (owner: no manual DAW steps) |
