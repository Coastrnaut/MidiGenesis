# Implementation Plan: Release-tail stop at the documented point (MG-2549)

**Branch**: `feat/g-transport` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2549-mg-2549-extends-mg-512-transport-state/spec.md`

## Summary

`TransportService::claimAndLoad` stops the player and then lets `TransportState::claim` log the previous owner's
"stopped"/"preempted" entries with the state's last synced position, which can be stale while the player runs. The
change syncs the state from the player immediately before the stop (the cut point), records the loaded material's
content end (end of the last audible note, seconds) at each claim, and marks log entries whose position is strictly
after the content end as in the release tail. The guide documents the rule.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (transport state, time map), mg_qtsupport (TransportService, PreviewPlayer)
**Storage**: none (session state only)
**Testing**: new QtTest `tests/qt/test_transport_release_tail.cpp` (mg_qt_tests, logical player, offscreen), CTest
alias `backlog.r8_276.ac01`; existing `test_transport_state`, `test_transport_service` unchanged
**Target Platform**: Windows x64 of record; Linux/macOS dev
**Project Type**: desktop app over a Qt-free core
**Performance Goals**: one extra position read per claim
**Constraints**: MG-512 behaviour otherwise unchanged; mg_core Qt-free; no device in tests
**Scale/Scope**: ~30 lines core, ~15 lines Qt service, one test file, one doc paragraph

## Constitution Check

- I Native toolchains: no new dependency. Pass.
- II Offline deterministic core: core state machine stays pure; the content end is passed in. Pass.
- III Modular engines: no renderer change (the tail length is the export default). Pass.
- IV MIDI correctness: no score change. Pass.
- V Proportionate verification: logical-player test, device listening stays owner-pending (honest). Pass.
- VI Honest claims: no audibility claim. Pass.
- VII Privacy: nothing leaves the machine. Pass.

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/2549-mg-2549-extends-mg-512-transport-state/
├── plan.md research.md data-model.md quickstart.md
├── contracts/transport-cut-point.md
├── checklists/requirements.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/core/transport.h  src/core/transport.cpp   contentEnd, releaseTail, claim(..., contentEnd)
include/midigenesis/qt/transport.h    src/qt/transport.cpp     sync before stop; contentEndSeconds(c)
tests/qt/test_transport_release_tail.cpp                         new
tests/qt/CMakeLists.txt                                          backlog.r8_276.ac01 alias
docs/guides/professional.md                                      transport paragraph
```

**Structure Decision**: extend MG-512's two layers in place; no new class.

## Complexity Tracking

None.
