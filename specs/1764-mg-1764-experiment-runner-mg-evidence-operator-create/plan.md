# Implementation Plan: Fresh isolated workspace per study cell (MG-1764)

**Branch**: `feat/g005-runner` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

`kit run` gives every cell that enters its operation a new `work/<cell id>/` with a `cache/` folder (a leftover folder is
removed first), passes both paths in the operation context, and writes `workspace`, `cache` and
`workspace_listing_sha256` on the cell's `started` journal line before the operation runs; the folder is removed after the
cell. `kit replay` gives replayed cells the same fresh folder and refuses a receipt whose recorded attempt id or sequence
differs from the cell's (`refused: receipt of another cell <file>` / `refused: receipt sequence <file>`, counted in
`refused_receipts`).

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux and macOS)

**Primary Dependencies**: mg_evidence_lib (kit run, kit replay, the transport spy), mg_core (JSON, sha256)

**Storage**: the kit run folder named on the command line (`work/`, `attempts.jsonl`, `responses/`)

**Testing**: CTest `backlog.cap_0290.ac01_apply_fresh_isolated_workspace_study` (label `evidence`): a CMake script driving
the test executable `mg_evidence_g005` (mg_evidence plus the test-only operation `cell_peek/1`) on planted dev plans

**Target Platform**: Windows x64 of record; Linux and macOS dev builds

**Project Type**: the experiment runner's kit commands (`mg_evidence kit run`, `kit replay`)

**Performance Goals**: listing a fresh cell folder costs nothing measurable (two entries)

**Constraints**: Qt-free, offline, real sends 0, portable standard C++; the journal keeps its existing fields

**Scale/Scope**: two source files changed (kit/run/run.cpp, kit/records/replay.cpp), one header field, one test program,
one CMake test script

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++/CMake only | Pass |
| II Local-first, offline, deterministic core | no network, mock/replay only, mg_core untouched | Pass |
| III Modular engines | changes stay inside the kit run/replay commands | Pass |
| IV Verified MIDI correctness | not touched | Pass |
| V Proportionate verification | one planted CTest with the run and replay parts | Pass |
| VI Honest quality claims | the journal records facts (paths, hashes), no claims | Pass |
| VII Provenance and privacy | receipts are checked against their cell; nothing leaves the run folder | Pass |

Post-design re-check: unchanged, all pass. No complexity to justify.

## Project Structure

### Documentation (this feature)

```text
specs/1764-mg-1764-experiment-runner-mg-evidence-operator-create/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/kit/ops/registry.h          # OpContext.cacheDir
tools/evidence/kit/run/run.h, run.cpp      # freshCellWorkspace + listingSha256; started-line fields
tools/evidence/kit/records/replay.cpp      # fresh replay workspace; receipt check
tests/evidence/g005/g005_main.cpp          # mg_evidence_g005: mg_evidence + cell_peek/1 (test only)
tests/evidence/g005/cells.cmake            # the acceptance script
tests/evidence/g005/peek-def.json          # planted definition (three cells)
tests/evidence/g005/mock-two.json          # planted definition (two transport-using cells, replay part)
tests/evidence/CMakeLists.txt              # registration
```

**Structure Decision**: extend the existing kit commands; the test executable follows the MG-1046 planted_main pattern.

## Complexity Tracking

None.
