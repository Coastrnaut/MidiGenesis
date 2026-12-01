# Implementation Plan: MG-431 Piano roll integration gate

**Branch**: `worktree-agent-a63a7935fad8c7b7e` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

One integration test, `tests/gui/test_layered_roll_gate.cpp` (no production code expected; defects found are fixed
in their features' files), driving real widgets offscreen against a real SQLite workspace in a temporary directory:
`StudioDocument::attachWorkspace` (MG-327) + `LayeredRollEditor` + `LayeredRollWidget` + `PianoKeyboardWidget` +
`TransportAuditionOutput`/`KeyAuditioner` on a logical `TransportService` + `RollTransportBridge`.
Fixture: `stressSong(431, 7000, 160)` with a 3/4 meter change at bar 81 (zero-based 80), track 2 locked, three locked
notes on track 4. Slots:
1. `keyboardOnlyEditsAreExactVersions` - keyboard script (Ctrl+Right cursor, Ctrl+Space select, Up nudge, Right move,
   Alt+Shift+Right resize, = velocity, Ctrl+Enter create, Delete) on two tracks; per step: token sequence +1 and one
   `changed`; refused steps +0; then N undos restore the original bytes (each +1); reopen in a new document: same
   token and bytes; 0 mouse events used.
2. `locksHoldOnEveryPath` - mouse drag move, nudge, delete, velocity, paste into the locked track, multi-track bulk
   edit including it, approval of a candidate touching a locked note: locked material bytes unchanged, refusal codes.
3. `compareAndAudition` - proposal preview read-only, approval with the base token (one version), stale approval
   refused (ws.service.stale); key audition on the drum track and a pitched track through the transport (channel from
   the track; stop on release); playhead from the song transport.
4. `stableColours` - palette colour per track ID from the draw list before and after layer reorder/hide/show.
5. `nativeCapture` - when MIDIGENESIS_GATE_CAPTURE is set: grab the keyboard + roll (proposal preview, playhead,
   drum lanes) and save the PNG, print platform, size and host; otherwise skipped (QSKIP).

## Technical Context

C++20 MSVC /W4 /WX; Qt 6 Widgets/Test; mg_workspace_qt (SQLite) through mg_gui. No network.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass (test only) |
| V Test-first | Pass (the gate test is written first; failures fixed where they live) |
| VI Honest claims | Pass: native capture is a real grab; owner interactive smoke stays owner-pending |
| Studio 2.0 durable control | Pass: all edits through the workspace document |

## Project Structure

```text
tests/gui/test_layered_roll_gate.cpp; .autonomy/evidence/MG-431/ (red-phase, verification, native capture PNG + log)
docs/round3/research/piano-roll-integration-gate.md
```

Artifacts: [research.md](research.md), [data-model.md](data-model.md), [contracts/gate-contract.md](contracts/gate-contract.md), [quickstart.md](quickstart.md).

## Complexity Tracking

None. Post-design re-check: all gates pass.
