# Implementation Plan: MG-309 Information architecture

**Branch**: `worktree-agent-ac0778c3a71955abc` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/309-mg-309-information-architecture/spec.md`

## Summary

Design the Studio 2.0 information architecture (five workspaces, two presentation levels, global header and
common transport, shared-state rule) as a document, and map every existing studio action, dock, named control,
control family and dialog to a workspace, level and discovery path in a capability map. An offline Python
checker extracts named objects from `src/gui/*.cpp` (literal `setObjectName` plus known naming helpers, failing
on unknown naming sites), parses the map and fails on orphans, stale rows, duplicates, missing/invalid fields and
Professional-only rows unreachable from AI-first. A negative self-test seeds each defect class on temp copies.
No GUI code changes in this feature.

## Technical Context

**Language/Version**: Python 3.10+ standard library (development tool, as for existing governance checks); Markdown docs.

**Primary Dependencies**: none beyond the standard library; reads C++ sources as text.

**Storage**: files in the repository (`docs/round3/ux/`), no runtime storage.

**Testing**: CTest entries `ux.capability_map` and `ux.capability_map_negative` (unittest), registered through `tests/round3_ux.cmake` included from `tests/CMakeLists.txt` inside the `Python3_FOUND` guard. They also run in the core-only preset (no Qt needed: the checker reads text).

**Target Platform**: native Windows x64 build tree; checker is platform-neutral.

**Project Type**: desktop application (Qt Widgets studio) — design artifacts only in this feature.

**Performance Goals**: checker under 5 s on the current tree.

**Constraints**: offline, no network, no Qt, no edits to GUI behaviour; no fabricated usability claims.

**Scale/Scope**: 235 named objects at baseline e637254 (23 actions, 14 docks, 1 window, 196 controls, 1 control family; research R1) plus 5 dialogs and 7 menus mapped as unnamed surfaces. Accepted AI-first route keywords for Professional rows: `View`, `menu`, `level switch`, `command search`, `Ctrl+`.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| I Native toolchain | Pass: no build changes beyond a CTest include; Python is a dev tool like existing governance tests. |
| II Offline core / Qt-free | Pass: no code in mg_core; checker reads text, no network. |
| III Modular engines | Pass: no module changes. |
| IV MIDI correctness | Not affected. |
| V Test-first evidence | Pass: red-phase log recorded before the map exists; negative self-test. |
| VI Honest claims | Pass: map is a design; step counts are targets, not measurements; no usability result claimed. |
| VII Provenance | Pass: sources S380..S383 verified and registered; original text only. |
| Studio 2.0 | Pass: follows AutoCreator section 4 (five workspaces, two levels, header, no feature removed by hiding). |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/309-mg-309-information-architecture/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/capability-map-format.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
docs/round3/ux/information-architecture.md   # workspaces, levels, header, shared-state rule, decisions
docs/round3/ux/capability-map.md             # one row per capability (checker oracle input)
docs/round3/research/information-architecture.md  # research notes S380..S383
scripts/ux_gui_inventory.py                  # extractor of named objects from src/gui
scripts/ux_capability_check.py               # map parser and checker
tests/scripts/test_ux_capability_check.py    # negative self-test (temp copies)
tests/round3_ux.cmake                        # CTest registration for Round 3 UX/design checks
docs/research/sources.json, source-register.md, scripts/research_check.py (allow Round 3 IDs and categories)
```

**Structure Decision**: Python checkers beside existing governance scripts; a separate CMake include keeps
Round 3 UX test registration out of the busy shared block of `tests/CMakeLists.txt`.

## Complexity Tracking

No violations.
