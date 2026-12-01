# Implementation Plan: MG-396 Global transport

**Branch**: `worktree-agent-ae993ddbb57e86810` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/shell/transport_bar.h`, `src/shell/transport_bar.cpp`, Qt-free): `TransportReadout {state,
owner, position, tick, tempo, key, meter, loop, stale; text()}`; `transportReadout(song, snapshot)` (song-owned
position seconds -> tick through the song's tempo map -> bar.beat.tick; tempo at tick; key = last key change at or
before the bar (later entry wins); meter at the bar; other owners -> song start and owner named; loop text when the
song owns an active loop); `keyAtBar`, `keyName`; `loopRange(song, selection)` (selection, else whole song rounded up
to whole bars; `shell.transport.empty_song`).

Qt:
- MainWindow (both shells): `actionPlay` / `actionStop` dispatcher commands (handlers = existing togglePlayback /
  stopPlayback); menu actions dispatch with Menu/Shortcut source; keys unchanged.
- `src/gui/global_transport_bar.{h,cpp}` `GlobalTransportBar` (`globalTransport`): buttons `transportToStart`,
  `transportPlay`, `transportStop`, `transportLoop` (checkable), slider `transportSeek` (user actions only seek the
  loaded song), labels `transportPosition`, `transportTempo`, `transportKey`, `transportMeter`, `transportState`;
  refresh on transport stateChanged/ownerChanged, document changes and a 100 ms timer only while playing; emits
  `playheadMoved(tick)` -> the shell's SharedPlayhead (timeline views follow).
- StudioShell: bar in the header between the tabs and the level button; commands `actionTransportToStart` (seek 0 when
  the song is loaded) and `actionTransportLoop` (toggle; `shell.transport.not_loaded` refusal with a status message;
  range from the classic timeline's bar selection) in the Transport menu (`Return to s&tart`, `&Loop` Ctrl+L).

## Technical Context

C++20 MSVC /W4 /WX, Qt 6 Widgets. Tests: `core.shell_transport` (fixed tempo/key/meter example; 2,000 random
positions over 40 random tempo/meter maps vs a tick-stepping reference; owners; loop text; stale; loop range);
`test_global_transport` (one bar in the header outside the pages; play via button / menu / Space give the same state;
10 workspace/level switches while playing keep the same bar, playing state and non-decreasing position; stop applies
everywhere; return to start; seek; loop on/off and refusal when not loaded; readout matches the core function; no
playback starts on switches or document changes) RUN_SERIAL. Regression: test_studio, test_track_mixer,
test_instrument_preview, test_key_audition, test_keyboard_action_map.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| VI Honest claims | Pass (logical transport; device output owner-pending, not claimed) |
| Accessibility (S679) | Pass (no auto-play; Stop/Play reachable by key and button everywhere) |

## Project Structure

```text
include/midigenesis/shell/transport_bar.h, src/shell/transport_bar.cpp
src/gui/global_transport_bar.{h,cpp}, src/gui/studio_shell.{h,cpp}, src/gui/mainwindow.cpp
tests/core_standalone/shell_transport_check.cpp, tests/gui/test_global_transport.cpp, tests/shell.cmake
scripts/ux_gui_inventory.py (button helper), docs/round3/ux/keyboard.md, docs/round3/ux/capability-map.md
docs/round3/research/global-transport.md; sources S678, S679
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
