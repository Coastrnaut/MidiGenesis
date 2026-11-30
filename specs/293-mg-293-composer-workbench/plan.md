# Implementation Plan: MG-293 Composer workbench

**Branch**: `worktree-agent-adff72121e9265460` (spec dir `293-mg-293-composer-workbench`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/293-mg-293-composer-workbench/spec.md`

## Summary

A dockable "Composer workbench" panel in the Qt studio that shows the MGL plan stored with the open piece, generates
offline role proposals (typed MGL transactions), compares a proposal against the piece on a copy (semantic diff,
critic summary for both), auditions current or candidate with the preview player, revises proposal operations, and
approves the previewed candidate as exactly one StudioDocument undo step. All decisions (what to propose, preview,
stale checks, lock snapshot, fingerprint) live in a Qt-free core module `orchestration/workbench`; the Qt panel only
wires widgets to it and to `StudioDocument::apply`. Locks are enforced twice: the MGL transaction engine refuses
locked targets (existing, MG-159), and the workbench verifies a lock digest is unchanged before it lets an approval
through.

## Technical Context

**Language/Version**: C++20, MSVC 2022 (/W4 /WX)

**Primary Dependencies**: mg_core (mgl transactions/compiler/format, orchestration roles and independent critic), mg_mcp (built-in tool registry, read only), Qt 6 Widgets (studio), existing `mg::qt::PreviewPlayer`

**Storage**: plan stored as canonical MGL text in `Composition::metadata["mgl.plan"]` (saved with the project, restored by undo/redo)

**Testing**: QtTest; core unit test `test_composer_workbench_core` (tests/unit, also in the Qt-free core suite if applicable) and offscreen GUI test `test_composer_workbench` (tests/gui)

**Target Platform**: Windows x64

**Project Type**: desktop application + library

**Performance Goals**: compare of the fixture piece < 1 s (interactive)

**Constraints**: mg_core Qt-free and network-free; no network in the workbench; mocks/offline only; MainWindow touched minimally (MG-292 in parallel)

**Scale/Scope**: <= 8 proposals per generation; transactions <= 256 operations

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I Native toolchain | MSVC/CMake presets; new core module in mg_core (no Qt); Qt only in src/gui | PASS |
| II Offline deterministic core | Proposal source deterministic per (plan, piece, seed); no provider, no network | PASS |
| III Modular engines, safe integrations | Reuses MGL transactions, critic and tool registry; no new dependency | PASS |
| IV MIDI correctness | Changes only through MGL transactions (validated); candidate equals approved result byte for byte | PASS |
| V Test-first evidence | Red build log `.autonomy/evidence/MG-293/red-phase-build.log` before implementation | PASS |
| VI Honest quality | Provenance "offline algorithmic (no model)"; critic summaries are measurements; no listening claims | PASS |
| VII Provenance, license | Original fixtures; no copied music; MIT preserved; no external source needed (register feature map) | PASS |

Post-design re-check: PASS (core-no-qt and core-no-network unchanged; mg_gui gains a link to mg_mcp for the read-only tool list; no process or network patterns added).

## Project Structure

### Documentation (this feature)

```text
specs/293-mg-293-composer-workbench/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/workbench.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/workbench.h   # Qt-free workbench core (new)
src/orchestration/workbench.cpp                 # (new)
src/gui/composer_workbench.h/.cpp               # Qt panel (new)
src/gui/mainwindow.h/.cpp                       # create dock + View toggle (minimal)
src/gui/CMakeLists.txt                          # link mg_mcp (tool browser)
tests/unit/test_composer_workbench_core.cpp     # core tests (new)
tests/gui/test_composer_workbench.cpp           # offscreen end-to-end journey (new)
tests/core_standalone/composer_workbench_check.cpp # Qt-free check, every preset incl. core-only (new)
tests/CMakeLists.txt                            # register the Qt-free check
tests/fixtures/mgl/workbench/plan.mgl           # original fixture with locks (new)
docs/research/round2-musical-intelligence.md    # MG-293 entry
```

**Structure Decision**: core logic in `orchestration` (it combines mgl transactions with roles and the critic, both
already in mg_core); GUI in new files; the only shared-file edits are a few lines in mainwindow and gui CMake.

## Complexity Tracking

None.
