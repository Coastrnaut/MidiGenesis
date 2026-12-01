# Implementation Plan: MG-428 Playhead synchronization

**Branch**: `worktree-agent-a63a7935fad8c7b7e` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free core (`include/midigenesis/pianoroll/playhead.h`, `src/pianoroll/playhead.cpp`):
`tickAtSeconds(const TimeMap&, double)` (exact floor via `microsToTickExact`, clamped to [0, kMaxTick]),
`secondsAtTick(const TimeMap&, Tick)`; `PlayheadView {visible, tick, playing, loop (TickRange), stale}`;
`FollowController` (enabled, suspended; `onUpdate(Viewport&, tick, playing, gestureActive) -> bool scrolled`,
`onManualHorizontalNavigation(playing)`, `onPlaybackStarted()`, `onSeek()`, `pressF()`, `text()`), paging rule
(right 10% zone or off-screen -> scrollX so the playhead sits at 10% of the width, clamped);
`appendPlayheadOverlay(DrawList&, const PlayheadView&, const Viewport&, const RenderTheme&)` (loop band in the Grid
layer as a translucent rect + two edge lines, playhead line in the Overlay layer, culled); `playheadText()`.
Qt: `LayeredRollWidget::setPlayhead(PlayheadView)` (view-only: stores, calls follow, update(); never touches the
gesture or the sink), `followController()`, F key, Ctrl+L / Ctrl+Shift+L (signals `loopRequested(TickRange)` /
`loopClearRequested()`), Shift+double-click and Ctrl+Shift+Home (signal `seekRequested(Tick)`); manual horizontal
navigation paths (wheel Shift/Ctrl, keyboard zoom, Ctrl+Page, Z/X fit) call `onManualHorizontalNavigation`.
`RollTransportBridge` (src/gui/pianoroll_transport.h/.cpp, QObject): connects a `qt::TransportService` and a roll:
on `stateChanged` and on a 33 ms QTimer while playing reads `snapshot()`; song owner only; converts with the song's
TimeMap; forwards seek/loop requests to the service in seconds; refusals (`nothing loaded`, stale) go to the roll's
status text. It holds a const pointer to the song (read only).

## Technical Context

**Language/Version**: C++20 MSVC /W4 /WX; Qt 6 Widgets.
**Dependencies**: mg_core (time map, pianoroll), mg_qtsupport (TransportService).
**Testing**: `core.pianoroll_playhead` (10,000 random positions vs an independent rational oracle over tempo maps,
round trip tick->seconds->tick, clamps; follow: 5,000 simulated updates with random manual navigation, no automatic
scroll while suspended, playhead visible after every active update, resume rules, gesture deferral; overlay commands
and culling; texts). `test_layered_roll_playhead` (widget + bridge with a logical TransportService: playhead follows
the snapshot, preview owner ignored, F/Ctrl+L/seek gestures produce exactly one request each, manual Shift+wheel
suspends follow, 1,000 updates with a recording sink = 0 edits and identical song bytes).
**Constraints**: no network; follow/playhead state not persisted; UI thread only paints.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass (conversion, follow, overlay in mg_core) |
| IV MIDI/time correctness | Pass: exact MG-513 conversions |
| V Test-first | Pass |
| Studio 2.0 single transport | Pass: the roll only reads MG-512 and sends requests |

## Project Structure

```text
include/midigenesis/pianoroll/playhead.h, src/pianoroll/playhead.cpp
src/gui/pianoroll_raster.h/.cpp (playhead API, keys, manual-navigation hooks)
src/gui/pianoroll_transport.h/.cpp (bridge)
tests/core_standalone/pianoroll_playhead_check.cpp, tests/pianoroll.cmake, tests/gui/test_layered_roll_playhead.cpp
docs/round3/research/playhead-synchronization.md; sources S664, S665
```

Artifacts: [research.md](research.md), [data-model.md](data-model.md), [contracts/playhead-contract.md](contracts/playhead-contract.md), [quickstart.md](quickstart.md).

## Complexity Tracking

None. Post-design re-check: all gates pass.
