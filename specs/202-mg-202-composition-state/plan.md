# Implementation Plan: MG-202 Composition state

**Branch**: `worktree-agent-a57c2f0b3686466cf` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Create the Qt-free orchestration module (`include/midigenesis/orchestration/`, `src/orchestration/`, added to
`MG_CORE_MODULES`) with `state.h`: an in-memory `orch::CompositionState` that publishes immutable
`std::shared_ptr<const Snapshot>` revisions of an MG-159 `mgl::Project` (MGL plan + score of record) plus the
resolved motif library (MG-153 `resolveMotifs`), a timeline summary, intent constraints, a lock summary and an
append-only history. Every change is a `ChangeRequest` (transaction, plan revision, constraint update, lock update,
revert) that is staged (validated, applied to a private copy, previewed with an MG-159 `ScoreDiff`) and applied
only by a matching user `Approval` while its base sequence is still current. An independent lock invariant
(locked tracks, notes, chords, sections identical) runs on every staged result in addition to the MG-157/MG-159
lock rules. Roles (MG-203+) never receive the state object, only snapshots.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only: `mgl::applyTransaction`, `mgl::revisionOf`, `mgl::diffProjects`, `mgl::compile` (base composition), `mgl::resolveMotifs`, `mgl::dumpCanonical`, `toJson(Composition)`; `<mutex>`, `<memory>`

**Storage**: in memory (persistence out of scope)

**Testing**: QtTest `test_orch_state` (concurrency with `std::thread`, stale, locks, approvals, history, revert, bounds); Qt-free `core.orchestration_standalone` (`tests/core_standalone/orchestration_check.cpp`) in every preset including core-only

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: `current()` is O(1) (mutex + shared_ptr copy); staging cost = one transaction/compile on a copy

**Constraints**: no Qt, no network, no filesystem in `src/orchestration` (`scripts/threat_check.py` surface policy); deterministic; existing fixtures and hashes untouched

**Scale/Scope**: 1 header, 1 source, 1 unit suite, 1 standalone check, 1 fixture

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass (MSVC/CMake presets) |
| II Offline deterministic core | Pass: mg_core, no I/O, no provider |
| III Modular engines, safe integrations | Pass: new module only consumes the public MGL API; MGL sources untouched |
| IV MIDI correctness | Not affected (score produced by existing compiler/transactions) |
| V Test-first | Pass: red build recorded at `.autonomy/evidence/MG-202/red-phase-build.log` |
| VI Honest quality | Pass: no quality claims; state is coordination only |
| VII Provenance | Pass: no external source needed (register rationale for MG-202 already present) |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/state.h      # new: Snapshot, IntentConstraint, ChangeRequest, Approval, CompositionState
src/orchestration/state.cpp                    # new
src/CMakeLists.txt                             # + orchestration in MG_CORE_MODULES
tests/unit/test_orch_state.cpp                 # new QtTest suite
tests/core_standalone/orchestration_check.cpp  # new Qt-free check (core.orchestration_standalone)
tests/CMakeLists.txt                           # + core.orchestration_standalone
tests/fixtures/orchestration/state_project.mgl # new original fixture (locks, theme, phrase, two sections)
docs/orchestration/composition-state.md        # new developer notes
```

## Complexity Tracking

None.
