# Implementation Plan: No hash or record of the evidence tool is made from a partial list of files

**Branch**: `feat/mg-4089-5003-5004-evidence-lists` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/5003-mg-5003-evidence-walks-refuse-partial-lists/spec.md`

## Summary

The walks whose result is hashed, recorded or reported as clean use the listing of MG-4089, which refuses instead of ending early. A listed file that can't be read is refused where its hash is recorded.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: `mg_evidence_lib`; the listing of MG-4089 on the same branch

**Storage**: files only; no format changes

**Testing**: CTest, `evidence.listing_walks` and `evidence.listing_denied`

**Target Platform**: Windows x64; Linux and macOS through the same code

**Project Type**: command-line tool

**Performance Goals**: as before

**Constraints**: every hash of a readable folder stays the same

**Scale/Scope**: 13 walks in 12 files

## Constitution Check

| Principle | Result |
|---|---|
| Platform rules, no Qt in the core | Pass: tools/evidence only |
| Offline | Pass |
| Tools in C++ and CMake, no new Python | Pass |
| Evidence and records | Pass: hashes of readable folders are unchanged, shown with fixed values |
| Tests before acceptance | Pass |

No violation. Checked again after the design: the same.

## Design

| Walk | Place | On a fault |
|---|---|---|
| folder hash of a run's inputs | run_state.cpp `sha256Path` | 3 `evidence.io.list` / `evidence.io.read` |
| listing hash of a kit run | kit/records/record.cpp `listingSha256` | the same |
| listing hash of a cell's workspace | kit/run/run.cpp `workspaceListingSha256` | the same |
| outputs of a run-all stage | journal.cpp `filesUnder`, `outputsOf` | the same |
| hash of the experiment scripts | experiments.cpp `scriptsSha256` | the same |
| outputs of a release | release.cpp `releaseOutputs` (taken out of the assemble step, so that a test can call it) | the same |
| left-out files of a published view | kit/records/sanitize.cpp, listed before the view is made | the same |
| map of the files that use a recipe | kit/recipes/recipe_decide.cpp; a file that can't be read is refused too, not passed over | the same |
| stray files of a kit run | kit/run/run.cpp `filesOutside` | 3 `evidence.io.list` |
| leak scan of a listening packet | kit/packet/packet.cpp | 3 `evidence.io.list` / `evidence.io.read` |
| count of a marker in outputs | entries/e15.cpp `outputCount` | the same |
| scan of an operator session | ne6_operator_scan.cpp | 7 `evidence.input.unreadable`, as for an unreadable file |
| files of an operator session | op_child.cpp `filesUnder` | 3 `op.io.list` |

**Left as they are, because nothing is hashed or recorded from them, or they are not at risk**: cleanroom.cpp (finds a program), ne6/workspace.cpp (`listingSha256` of a folder made a moment before and empty; read-only
marks), kit/ops/operations.cpp (cleans its own work folder), runner_commands.cpp (a list on the screen), history.cpp, backup.cpp, cards.cpp, tables.cpp, results.cpp, sources.cpp and the entries that look for one named file.

**Wording for the owner** (new): the texts of MG-4089's plan, and `cannot read sub/a.txt` (exit 3, `evidence.io.read`).

## Project Structure

### Documentation (this feature)

```text
specs/5003-mg-5003-evidence-walks-refuse-partial-lists/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/refusals.md
└── checklists/
```

### Source Code (repository root)

```text
tools/evidence/                       # the files of the table above, files.h, release.h (new)
tests/evidence/listing/test_listing.cpp, denied.cmake
```

**Structure Decision**: one listing for all; each place keeps its own way to write paths and lines, so no hash changes.

## Complexity Tracking

No violation to justify.
