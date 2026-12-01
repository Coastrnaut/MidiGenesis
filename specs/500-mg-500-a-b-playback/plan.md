# Implementation Plan: MG-500 A/B playback

**Branch**: `500-mg-500-a-b-playback` (worktree branch `worktree-agent-a32b142dbe05b8601`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free plan in `mg_core` (`include/midigenesis/export/ab_audition.h`, `src/export/ab_audition.cpp`, module export next
to the MG-516 mixer): `prepareAbPair(original, candidate, mix, idA, idB)` copies, per shared track ID, A's channel,
program, mute, solo and tick-0 CC7/CC10 onto a copy of B (each replacement reported, tracks only in B listed), applies
the same `applyPreviewMix` to both and builds content keys `ab|A|<idA>|<mix>` / `ab|B|<idB>|<mix>`;
`planAbSwitch(from, to, seconds, playing, target)` maps the position through the same tick, clamps to the target's end
and keeps the play state. Qt `AbAuditionController` (src/gui) drives the single `qt::TransportService` as owner
candidate_audition (labels "A"/"B"): load A paused; switch = stop -> claimAndLoad other key -> keep loop on ticks ->
seek -> play if it was playing; invalidate = stop + stale + transport invalidate; optional external output through
`qt::MidiOutputService` (stop in-app transport first; safe reset on switch; injectable clock). `AbAuditionPanel` offers
labelled buttons, Ctrl+T, state text and the replaced-settings list.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets (panel, controller).

**Primary Dependencies**: MG-512 TransportService/TransportState (single owner, events), MG-518 render cache (content
keys), MG-516 `PreviewMix`/`applyPreviewMix`/`midiVolumeOf`/`midiPanOf`, MG-523 `MidiOutputService`,
`MockMidiOutputPort`, `safeResetMessages`, `TimeMap::secondsToTick/tickToSeconds/positionAtSeconds`.

**Storage**: none.

**Testing**: `core.ab_audition` (Qt-free): alignment matrix with exact report lines, inputs untouched, shared mix on
both, key determinism and sensitivity, switch mapping across tempo maps and clamping. `test_ab_audition` (offscreen,
TransportService without device): position and play state across switches, Stopped before Played and no Preempted in
the event log, cache reuse with identical fingerprint, stale refusal; external path on MockMidiOutputPort with a MOCK
clock (safe reset first, only B note-ons after it, nothing left sounding); panel names, Ctrl+T, state text.

**Constraints**: no real device or listening claims; UI thread drives the transport as other studio owners do.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: pair/switch planning in mg_core. |
| VI Honest claims | Pass: LOGICAL/ACTUAL/MOCK labels; speaker listening owner-pending. |
| Studio 2.0 one sound source | Pass: single transport owner; external output stops the in-app player. |
| VII Provenance | Pass: S883 registered. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/export/ab_audition.h, src/export/ab_audition.cpp
src/gui/ab_audition_controller.{h,cpp}, src/gui/ab_audition_panel.{h,cpp}
tests/core_standalone/ab_audition_check.cpp, tests/candidate_comparison.cmake, tests/gui/test_ab_audition.cpp (RUN_SERIAL)
docs/round3/research/mg-500-a-b-playback.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Divergence note

The controller is not yet wired into the studio window (MainWindow transport/mixer); the host passes the transport, the
preview mix and the instrument backend. The studio shell hosting is later work (MG-392..406 pattern).

## Complexity Tracking

None.
