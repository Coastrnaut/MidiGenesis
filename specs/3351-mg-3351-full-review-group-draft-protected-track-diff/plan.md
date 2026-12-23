# Implementation Plan: A locked track refuses a mute, solo, program or volume change, and tests prove it

**Branch**: `feat/spec-ahead-9` (spec ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: specs/3351-mg-3351-full-review-group-draft-protected-track-diff/spec.md

## Summary

Test-only. Two Qt-free check programs prove what main already does: the workspace service refuses a commit that changes
a locked track's mute, solo, program or volume, and MCP `arrangement.apply` refuses a mute or program change on a
locked part; both leave nothing stored, and the same changes on an unlocked track are accepted. No product code,
output or golden changes.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang presets)
**Primary Dependencies**: mg_core (workspace service, orchestration lock check); mg_mcp for the MCP program
**Storage**: the workspace service's in-memory store, as in tests/core_standalone/locked_bars_workspace_check.cpp
**Testing**: CTest; programs run through `mg_core_tests`
**Target Platform**: Windows x64 (record), Linux and macOS (CI)
**Project Type**: library tests
**Performance Goals**: each program under 5 s
**Constraints**: mg_core never links Qt; no `_WIN32`; no network, provider or file outside the test's temp store
**Scale/Scope**: two programs, about 250 lines together

## Constitution Check

| Principle | Status |
|-----------|--------|
| Qt-free core (I) | Pass: both programs link mg_core or mg_mcp only |
| Offline default | Pass: no provider, no network |
| Locks and transactional changes | Pass: the feature proves them; no behaviour changes |
| Historical hashes | Pass: no fixture or golden changes |
| No metric registry rows (decision 325) | Pass: none |

Post-design re-check: unchanged.

## What the tests call (read from main)

| Path | Source | Refusal |
|------|--------|---------|
| Workspace commit of a changed locked track | src/workspace/service.cpp, `orch::lockViolations` (src/orchestration/state.cpp:442, whole-track equality) | `ws.service.locked`, message "change alters locked material: ..." naming the track |
| Unlock and change in one commit, kind lock_change | src/workspace/service.cpp (lock_change content check) | `ws.service.lock_change_content` |
| Unlock and change in one commit, another kind | src/workspace/service.cpp ("lock changes need kind lock_change") | `ws.service.locked` |
| MCP `arrangement.apply` on a locked part | src/mcp/tools/arrangement_tools.cpp → `WorkspaceSessions::createCandidate` (src/mcp/workspace.cpp:250) → `mgl::applyTransaction` adjust_track (src/mgl/transaction.cpp:397) | `mcp.workspace.transaction_refused`, message starting "mgl.tx.locked_track:" |

## Design

1. `tests/core_standalone/protected_track_mix_check.cpp` (mg_core), registered in tests/workspace/CMakeLists.txt as
   `core.protected_track_mix` (PASS_REGULAR_EXPRESSION "protected_track_mix_check: OK"). A song with tracks Lead
   (locked, program 0, one controller 7 event at tick 0 value 100) and Bass (unlocked, the same). Cases, each through
   the service as the person (interactive):
   - `mute`, `solo`, `program` (0 → 33), `volume_added` (controller 7 value 64 at tick 960), `volume_changed` (the tick-0
     event 100 → 64) on Lead: refused with `ws.service.locked`, message names "Lead"; head revision id, version count and
     the head version's serialized song bytes (SHA-256) unchanged.
   - The same five on Bass: accepted, version count +1 each.
   - `mixed` (mute Lead and Bass together): refused, Bass unchanged too.
   - `unlock_mute_lockchange` and `unlock_mute_other`: the two refusals of the table.
   - `agent_mute`: the mute on Lead proposed by an agent caller: `ws.service.locked`.
2. `tests/mcp/protected_track_mix_check.cpp` (mg_mcp, the fixture of tests/mcp/mcp_workspace_fixture.h), registered in
   tests/mcp/CMakeLists.txt as `mcp.protected_track_mix`. `arrangement.apply` with `mute: true` and with `program: 33` on
   locked part Lead: `mcp.workspace.transaction_refused`, message prefix "mgl.tx.locked_track:", candidate list empty,
   project revision unchanged; the same on Bass: success.
3. Planted faults (each run as a separate mode of the check, by environment variable `MG_PLANT` read only by the test,
   which applies the fault to the copy of the track the check compares, never to product code):
   - "mute ignored": the check's expected-refusal helper is fed a song where only `muted` differs and the comparison is
     done with a whole-track equality that skips `muted`; the case must then report the mismatch and fail.
   Rejected: a test-only fault switch in the product's lock check (a product change the ask does not want). Instead the
   planted faults are applied by mutating the expectation: each mode swaps one refused case for its unlocked twin
   (expects a refusal on Bass), which must fail. Modes: "mute on unlocked", "program on unlocked", "volume on unlocked",
   "nothing stored skipped" (the stored-bytes check run against a deliberately changed copy, which must fail).

## Project Structure

```text
specs/3351-mg-3351-full-review-group-draft-protected-track-diff/
├── spec.md, plan.md, research.md, quickstart.md, tasks.md, checklists/
tests/core_standalone/protected_track_mix_check.cpp   (new)
tests/workspace/CMakeLists.txt                       (one registration)
tests/mcp/protected_track_mix_check.cpp              (new)
tests/mcp/CMakeLists.txt                             (one registration)
```

No data-model.md or contracts/: the feature adds no entity and no interface.

## Tests

CTest regex: `^(core\.protected_track_mix|mcp\.protected_track_mix|core\.locked_bars_workspace|core\.section_lock_notes|core\.r6_section_lock_notes|mcp\.lane_id_fields)$`

## Complexity Tracking

About 1.5 h. No split. If a case is accepted that the table says is refused, that is a product fault: report it to the
Lead at once and fix it under this id before the tests are recorded (FR-005).
