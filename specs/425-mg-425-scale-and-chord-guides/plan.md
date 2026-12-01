# Implementation Plan: MG-425 Scale and chord guides

**Branch**: `worktree-agent-af14609098ad1970f` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/pianoroll/guides.h`, `src/pianoroll/guides.cpp`, mg_core, Qt-free):
- `GuideSettings {scale = true, chord = true}`; `bool any() const`.
- `GuideKind {Scale, Chord}`; `GuideRegion {kind, start, end, pitchClasses (sorted), emphasis (tonic/root pc or -1),
  label, known}`.
- `harmonyRegions(song)`: scale regions from `song.key` and `keyChanges` (bar -> tick, sorted by bar; a later change
  at the same bar wins; last region ends at `max(song.endTick(), last change) + one bar`); scale pitch classes from
  `theory::findScale(scale)` + `scalePitchClasses(tonic, ...)`, unknown scale -> `known = false`, no classes. Chord
  regions from `song.chords` (zero-length ignored; a later-starting chord truncates the previous one), pitch classes =
  stored classes plus root, label = symbol (or the root name).
- `guideDrawList(regions, settings, vp, theme)`: per visible region and visible row whose pitch class is marked: one
  rect clipped to the viewport (x from `xOfTick(start)` to `xOfTick(end)`); scale -> `FillPattern::Dots`,
  chord -> `FillPattern::Diagonal`; emphasised rows (tonic/root) in a separate batch with `Outline::Thick`; labels in
  the Label layer at each region start (`Key: D dorian`, chord symbol). All batches non-solid or outlined.
- `insertGuides(DrawList&, guides)`: inserts the guide batches after the Background batches (styles re-indexed), labels
  after everything; returns the result. With settings off nothing is inserted.
- `describeGuides(regions, settings, tick)`: "Guides: key C major; chord Dm7 (D F A C)." / "Guides off."

Qt (`pianoroll_raster.*`): `setGuideSettings(GuideSettings)` / `guideSettings()` (initially both off),
`currentDrawList()` inserts guides when any is on and a song is set; keys K (scale) and J (chord) toggle; accessible
description adds `describeGuides` at the note cursor's start or the view's left edge.

## Technical Context

C++20 MSVC /W4 /WX; Qt 6 Widgets. Tests: `core.pianoroll_guides` (fixed examples; randomized >= 1,000 songs x random
viewports: every guide rectangle's (row, pixel span) equals a brute-force per-column reference and vice versa; every
guide batch non-solid or outlined; labels per region; settings off -> draw list identical to `buildDrawList`; settings
on -> note rectangles identical; unknown scale handling) and `test_layered_roll_guides` (K/J toggles, off equals
baseline draw list digest, accessible text, song unchanged).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| Read-only (no edits, no persistence) | Pass |
| Accessibility (colour-independent cues, text description) | Pass |
| VI Honest claims | Pass |

## Project Structure

```text
include/midigenesis/pianoroll/guides.h, src/pianoroll/guides.cpp
src/gui/pianoroll_raster.{h,cpp}
tests/core_standalone/pianoroll_guides_check.cpp, tests/pianoroll.cmake, tests/gui/test_layered_roll_guides.cpp
docs/round3/research/scale-and-chord-guides.md; sources S618, S619
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
