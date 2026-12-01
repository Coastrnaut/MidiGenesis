# Implementation Plan: MG-426 Drum lanes

**Branch**: `worktree-agent-a63a7935fad8c7b7e` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free core (`include/midigenesis/pianoroll/drums.h`, `src/pianoroll/drums.cpp`): the General MIDI Level 1
percussion key map (35..81, 47 names, S660/S661), channel classification (`isPercussionChannel(channel)` = channel ==
`kPercussionChannel`), the lane presentation of the active track (piano keys / drum lanes / percussion pitch view,
channel notice, audition channel, mode text) and the drum-lane row layout over a `Viewport` (rows equal the roll's
pitch rows, so hit testing, snap and editing are untouched). The scene carries each track's channel and role
(`TrackItems::channel`, `TrackItems::role`) so the roll can classify without the song.
Qt: `PianoKeyboardWidget` gains `setLanePresentation()` and paints drum lanes (flat rows, names, no black keys) and
uses the presentation's audition channel through a channel-aware audition seam; `LayeredRollWidget` computes the
presentation from its scene and active layer, toggles pitch view with Ctrl+Shift+D, shows the mode/notice text and
appends drum names to note labels of percussion tracks in drum-lane mode; it emits `lanePresentationChanged` so an
attached keyboard follows.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the strip and the roll.
**Primary Dependencies**: mg_core (score, pianoroll); Qt 6 Widgets/Test.
**Storage**: none (view state only).
**Testing**: `core.pianoroll_drums` (name table vs an independent oracle file written from S661, classification over
>= 1,000 random tracks incl. invalid channels, layout rows equal keyboard rows at many row heights and scrolls, no
black/pitch labels in drum-lane rows, label thresholds, descriptions, presentation texts, audition channel, scene
carries channel/role); `core.pianoroll_drums_oracle` (Python recomputes the 128 names from its own table);
`test_layered_roll_drums` (offscreen widgets: drum track -> strip shows drum names in its accessible descriptions and
painted state, switching active tracks flips the strip, Ctrl+Shift+D toggles pitch view, notice for drums-role on
channel 2, audition records channel 9, song unchanged after 100 toggles/switches).
**Target Platform**: Windows x64.
**Performance Goals**: layout depends only on the viewport (at most 128 rows); no per-frame song scan.
**Constraints**: mg_core stays Qt-free; no network, no files.
**Scale/Scope**: 128 rows; any number of tracks.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass (MSVC/CMake/Qt 6) |
| II Qt-free deterministic core | Pass: table, classification and layout in mg_core |
| III Modular / optional integrations | Pass: audition seam unchanged for non-channel outputs |
| IV Verified MIDI correctness | Pass: channel 10 (zero-based 9) mapping tested exhaustively over channel values |
| V Test-first | Pass: red-phase log before implementation |
| VI Honest claims | Pass: no claim of compact lanes or GM2 kits |
| VII Provenance | Pass: S660, S661 registered; names are factual identifiers |
| Studio 2.0 durable control | Pass: no song writes; lane mode is view state |

## Project Structure

```text
include/midigenesis/pianoroll/drums.h, src/pianoroll/drums.cpp           (new, Qt-free)
include/midigenesis/pianoroll/scene.h, src/pianoroll/scene.cpp            (TrackItems channel, role)
include/midigenesis/pianoroll/keyboard.h                                  (ChannelAudition seam: optional channel)
src/gui/pianoroll_keyboard.*, src/gui/pianoroll_raster.*                   (drum-lane painting, presentation, toggle)
tests/core_standalone/pianoroll_drums_check.cpp, tests/fixtures/pianoroll/gm_percussion_oracle.txt
tests/scripts/pianoroll_drums_oracle.py, tests/pianoroll.cmake, tests/gui/test_layered_roll_drums.cpp
docs/round3/research/drum-lanes.md, docs/research/sources.json + source-register.md (S660, S661), review inventory
```

## Phase 0 / Phase 1

See [research.md](research.md), [data-model.md](data-model.md), [contracts/drums-contract.md](contracts/drums-contract.md),
[quickstart.md](quickstart.md).

## Dependencies

MG-425 (TransportAuditionOutput bridge): implementation waits until MG-421..425 are on main and merged here; the
channel-aware audition hook is attached to that bridge if it exposes a channel, otherwise via the new seam below.

## Implementation note (converge)

The planned `ChannelAuditionOutput` seam was not needed: after merging MG-421..MG-425, the strip plays through
`TransportAuditionOutput` -> MG-520 `KeyAuditioner`, which already builds the audition note on the active track's
channel (channel 10 for drum tracks). `LanePresentation::auditionChannel` is asserted equal to that channel in
`test_layered_roll_drums`. The presentation enum is named `LaneMode` (the MG-424 expression lanes already define
`LaneKind`).

## Complexity Tracking

None. Post-design re-check: all gates pass.
