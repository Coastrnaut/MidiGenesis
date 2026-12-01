# Implementation Plan: MG-512 Transport state

**Branch**: worktree branch (spec dir `512-mg-512-transport-state`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Dependency divergence**: MG-511 is pending. The lead moved the playback phase (MG-512..MG-516) ahead of candidate comparison (MG-497..MG-511), because playback does not depend on it. Later comparison features will claim the same transport.

## Summary

There is one transport per studio. It has two layers:

1. A Qt-free state machine, `mg::transport::TransportState` (`include/midigenesis/core/transport.h`, `src/core/transport.cpp`, in mg_core). It tracks the owner, content key, duration, position, play state, loop and stale flag, and keeps an event log.
2. The Qt service `mg::qt::TransportService` (`include/midigenesis/qt/transport.h`, `src/qt/transport.cpp`, in mg_qtsupport). It owns the only `PreviewPlayer`, renders and loads on claim, mirrors every operation into the core state, syncs position from the player, and emits `ownerChanged`, `preempted` and `stateChanged`.

`MainWindow` creates the service and passes it to `InstrumentPreviewPanel` and `ComposerWorkbench` in place of the raw player. `MainWindow::player()` stays as a read accessor (`transport()->player()`) for existing tests. The `playerStale_` flag in MainWindow is removed; the core stale flag replaces it.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, Qt 6 (Multimedia for the existing player only)
**Primary Dependencies**: mg_core (score, audio render, synth backend); mg_qtsupport (PreviewPlayer); mg_gui
**Storage**: none (session view state, per clarification)
**Testing**: `tests/unit/test_transport_state.cpp` (core state machine through QtTest), `tests/core_standalone/transport_check.cpp` (Qt-free preset), `tests/qt/test_transport_service.cpp` (logical player, no device), plus the existing `test_studio`, `test_instrument_preview` and `test_composer_workbench` extended with ownership checks. The suites that start the studio are already registered. `test_studio` is set RUN_SERIAL.
**Target Platform**: Windows x64
**Constraints**: no device in tests (`useDevice=false`); UI thread only; no network
**Scale/Scope**: 4 owner kinds; a single player

## Constitution Check

- I Native toolchain: CMake glob picks up the new files. Pass.
- II Offline, Qt-free core: the state machine is pure C++ with no I/O. Pass.
- V Test-first: the red-phase build log is recorded before the implementation. Planned.
- VI Honest claims: no speaker or audibility claim. The tests use logical playback. Pass.
- Studio 2.0: there are no document mutations here, so the workspace path is not affected. Pass.

Post-design re-check: unchanged, pass.

## Design

See [data-model.md](data-model.md) and [contracts/transport.md](contracts/transport.md).

Rules (the core enforces them; the service mirrors them):

- `claim(owner,label,key,duration)`: refuses `owner==None` (`transport.bad_owner`) and `duration<=0` (`transport.empty`), and leaves the state unchanged on refusal. Otherwise it stops. If the previous owner differs and is not None, it logs `Preempted(previous)`. It then sets the new owner, key and duration, position 0, Stopped, not stale, no loop, and logs `Claimed`.
- `isCurrent(owner,key)`: true when owner and key match and the material is not stale.
- `play()`: `transport.nothing_loaded` when there is no owner, `transport.stale` when stale. If position >= duration, it restarts at 0. Then Playing.
- `pause()`: Playing becomes Paused (position kept). Otherwise a no-op.
- `stop()`: Stopped, position 0.
- `seek(t)`: t is clamped to [0,duration]. When t reaches the duration while Playing, the state becomes Paused (at the end).
- `setLoop(a,b)`: b<=a clears the loop. Otherwise it is clamped to [0,duration].
- `sync(position, playerPlaying)`: the player's real position is copied. If the core says Playing but the player stopped, the state becomes Paused at the end and `Ended` is logged.
- `invalidate(owner)`: if the current owner matches, the material is marked stale, playback stops, and `Invalidated` is logged. `invalidateAll()` does this for any owner.
- `release(owner)`: only the owner can release. It stops, clears the owner, and logs `Released`.

The service's `claimAndLoad(owner, label, key, comp, opt, backend)` works as follows. If `isCurrent`, it returns ok with no re-render. Otherwise it checks that the composition has audible notes (`transport.empty`, state unchanged). It then stops the player, renders and loads it, and calls core claim with the player duration. On a render failure it calls `release`, so no stale material stays. Signals: `preempted(previousOwner)` is emitted before `ownerChanged`.

Rewiring:

- MainWindow `togglePlayback`: if the song is the owner and Playing, pause (a playing preview or audition is preempted instead, US1). Else, if the song owns current material and the state is Paused, play. Else claim the song (render with the MG-294 backend) and play. `stopPlayback`: transport stop. `StudioDocument::changed` calls `invalidate(Song)`. Backend change calls `invalidateAll()`.
- InstrumentPreviewPanel `preview()`: claim `InstrumentPreview` with key `track:<id>/program:<p>/mode:<m>/backend:<name>`, then play. `stop()` stops only while the panel is the owner.
- ComposerWorkbench `auditionCandidate()`: claim `CandidateAudition` with the label from the candidate preview, then play. `auditionCurrent()`: claim `Song` (the same material as the main transport), then play. The workbench may still be built without a service (it then owns a private logical service), which keeps the stand-alone construction working.

## Project Structure

```text
include/midigenesis/core/transport.h      (new, mg_core)
src/core/transport.cpp                    (new)
include/midigenesis/qt/transport.h        (new, mg_qtsupport)
src/qt/transport.cpp                      (new)
src/gui/mainwindow.{h,cpp}, instrument_preview.{h,cpp}, composer_workbench.{h,cpp}  (rewired)
tests/unit/test_transport_state.cpp, tests/qt/test_transport_service.cpp, tests/core_standalone/transport_check.cpp (new)
tests/gui/test_studio.cpp (ownership test added)
docs/round3/research/mg-512-transport-state.md (research note, S480, S481)
```

## Complexity Tracking

None.
