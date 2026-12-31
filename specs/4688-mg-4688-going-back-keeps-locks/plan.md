# Implementation Plan: Restore, undo and redo never change locked material

**Branch**: `spec/high-4670-4688` (MG-4688) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4688-mg-4688-going-back-keeps-locks/spec.md`.

## Summary

The shared lock rule gets two going-back steps: `GoingBack` (the person without the override, the default) no longer
exempts the locks it removes; it checks the content of everything locked at the head after taking the head's lock marks
over the target, exactly as a lock change does, and refuses `ws.service.locked`. `GoingBackOverride` (a command line
whose override was used, MG-1226) keeps today's behaviour. Lock marks may still change. Heard-as-before stays skipped
for both (MG-3561). Tests: a new Qt-free check, the MG-1226 check's studio-person line, and the history gate.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: `mg_core` workspace (Qt-free): `src/workspace/lock_rule.cpp`,
`include/midigenesis/workspace/lock_rule.h`, `src/workspace/service.cpp`

**Storage**: none new; a refusal writes nothing (the service's existing prepare-before-write order).

**Testing**: CTest. New `core.workspace_lock_going_back` (`tests/core_standalone/workspace_lock_going_back_check.cpp`,
registered in `tests/workspace/CMakeLists.txt` next to `core.workspace_lock_override_actor` at `:78-82`). Changed:
`tests/core_standalone/workspace_lock_override_actor_check.cpp:168-173`,
`tests/core_standalone/workspace_history_integration_check.cpp` (random restore/undo/redo cases and the invariant at
`:443-445`). Studio reason text: `tests/gui` undo refusal test that reads `undoRefused` (named in tasks).

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop studio plus Qt-free core library

**Performance Goals**: one extra locked-material comparison per going-back step, only when the lock summary changes;
no measurable change.

**Constraints**: mg_core stays Qt-free; Windows outputs unchanged except refused going-back steps; new message text is
owner wording.

**Scale/Scope**: 3 source files, 3 test files, 1 CMake registration.

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++/CMake only | pass |
| II Deterministic Qt-free core | rule change in mg_core, no Qt, no network | pass |
| IV Verified MIDI correctness | locked material can no longer change on the way back | pass |
| V Proportionate verification | one plant per FR with a named red test | pass |
| VI Honest quality | refusals name the material; nothing is written half-way | pass |
| Studio 2.0 (track/chord/note locks, user approvals) | locks enforced on every path but the explicit unlock and the recorded override | pass |
| Working rule (cycle-time rule 8) | MG-1226 FR-007 behaviour for the studio person changes under this new id, named as a supersession | pass |

Post-design re-check: unchanged, pass.

## Design by FR

- **FR-001..FR-003**: `lock_rule.h:29-34` gains `GoingBackOverride`. In `checkLockRule` (`lock_rule.cpp:116-150`),
  `GoingBack` no longer takes `delta.exempt()`; when the lock summary changed it checks
  `orch::lockViolations(before, withLockMarksOf(after, before))` (as `LockChange` does at `:136-140`, with the listening
  aids allowance kept) and refuses `ws.service.locked`. When the lock summary did not change, the existing check already
  refuses (exempt list is empty).
- **FR-005**: in `WorkspaceService::prepare` (`service.cpp:627-664`), the step becomes `GoingBackOverride` when
  `lockOverrideUsed` is true (set at `:655`); `locksMayChange` (`:643`, `lock_rule.cpp:117`) and the heard-as-before skip
  (`lock_rule.cpp:144`) treat both going-back steps alike. Agents and command lines without the override keep their
  earlier refusals (`:634-653`).
- **FR-004**: unchanged path: lock-mark-only differences pass `withLockMarksOf`.
- **FR-006**: message (owner wording, draft): "going back would change locked material: <material>; unlock it first,
  then go back; nothing was stored". `<material>` from `describeLockViolations` as in other lock refusals.
- **FR-007**: the history run checks, after every step, every note locked before the step (not only on main, and also
  when it disappears) and counts going-back refusals (`k.lockRefused`); restores and undos that hit the locked note are
  asserted refused with an unchanged store.

## Planted faults

| FR | Plant | Red test |
|---|---|---|
| FR-001..003 | `GoingBack` takes `delta.exempt()` again | `core.workspace_lock_going_back` restore, stale-undo, stale-redo cases |
| FR-004 | `GoingBack` refuses any lock delta | lock-only undo/redo case in the same test |
| FR-005 | override path mapped to `GoingBack` | `core.workspace_lock_override_actor` (script override restore refused) |
| FR-006 | message without the material | message case in the new test |
| FR-007 | same as FR-001 | `core.workspace_history_integration_standalone` |

## Project Structure

```text
specs/4688-mg-4688-going-back-keeps-locks/ (spec, plan, research, data-model, quickstart, contracts/, checklists/, tasks)

include/midigenesis/workspace/lock_rule.h
src/workspace/lock_rule.cpp
src/workspace/service.cpp
tests/core_standalone/workspace_lock_going_back_check.cpp      (new)
tests/core_standalone/workspace_lock_override_actor_check.cpp  (studio-person line flips)
tests/core_standalone/workspace_history_integration_check.cpp  (invariant and counts)
tests/workspace/CMakeLists.txt                                 (register the new check)
```

**Structure Decision**: one rule change in the shared lock rule, so every caller of the service (studio, CLI, MCP) gets it.

## Complexity Tracking

None.
