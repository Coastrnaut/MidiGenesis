# Implementation Plan: MG-440 Motif lane

**Branch**: worktree branch (spec dir `440-mg-440-motif-lane`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

The lane is a pure, read-only derivation in the Qt-free `arrange` module. It reads `Composition::motifs`, which hold
each motif's scale-step degrees, its durations and its provenance, and the `Note::motifId` tags. It builds a
`MotifLane` that lists each motif, its occurrences, and the relation of each occurrence to the motif.

To build occurrences, tagged notes are grouped per track and per motif id and sorted by (start, pitch, id). A run of
notes continues while each note starts exactly where the previous note ended. A run is split at the motif length, so
each piece is one occurrence.

Each occurrence is read as absolute scale steps in the key in force at its start, using MG-439 `keyAtBar` and
`theory::findScale`. The step of a pitch is `oct * n + idx`, where `idx` is its index in the scale. A pitch outside
the scale makes the relation unknown.

Relations are tested in a fixed order, each against the full motif or, for shorter runs, a prefix of it:

- pitch: identity or transposition, inversion, retrograde, retrograde inversion
- rhythm: same, augmented by an integer factor, diminished by an integer factor

For retrograde forms the rhythm comparison reverses the duration order. Unknown relations carry a reason.

- **Core**: `include/midigenesis/arrange/motif_lane.h`, `src/arrange/motif_lane.cpp`
  - `enum class PitchRelation { Original, Transposed, Inverted, Retrograde, RetrogradeInversion }`
  - `enum class RhythmRelation { Same, Augmented, Diminished }`
  - `enum class UnknownReason { None, PitchesDoNotMatch, RhythmDoesNotMatch, OutsideScale, SimultaneousNotes, MotifNotStored }`
  - `struct MotifRelation { bool known; PitchRelation pitch; int steps; RhythmRelation rhythm; int factor; bool fragment; std::size_t fragmentNotes; UnknownReason reason; std::vector<std::string> alsoMatches; std::string label() const; }`
  - `struct MotifOccurrence { std::string motifId; StableId trackId; std::string trackName; std::vector<StableId> notes; Tick begin, end; MusicalPosition beginPos, endPos; MotifRelation relation; std::string description; }`
  - `struct MotifEntry { std::string id; bool stored; std::size_t length; Tick totalDuration; std::string provenance; std::vector<MotifOccurrence> occurrences; }`
  - `struct MotifLane { std::string fingerprint; std::vector<MotifEntry> motifs; std::string text() const; }`. Stored motifs come first, in song order, followed by unknown ids sorted by id.
  - `MotifLane buildMotifLane(const Composition&)`
  - `MotifRelation relateToMotif(const MotifDef&, const std::vector<int>& steps, const std::vector<Tick>& durations, int scaleSize)`. This is exposed for oracle tests.
- **GUI**: `src/gui/motif_lane_panel.{h,cpp}`. `MotifLanePanel(StudioDocument*)` is read-only and not docked. It contains `motifLaneFilter` (all motifs or one), `motifLaneList` (motif rows and occurrence rows) and `motifLaneDetail`. The signal `occurrenceActivated(quint64 track, qint64 begin, qint64 end)` reports the selected occurrence. The panel is rebuilt on `StudioDocument::changed`.

## Technical Context

**Language/Version**: C++20 /W4 /WX. Qt 6 Widgets is used for the panel only.

**Testing**:

- `tests/core_standalone/motif_lane_check.cpp` (`core.motif_lane`):
  - Occurrences are built with the existing generator helpers `placeMotif`, `invert`, `retrograde`, `augment`, `diminish`, `transpose` and `sequence`, and with hand-built notes. The oracle is the transformation that was applied.
  - Coverage of tagged notes: each tagged note is in exactly one occurrence.
  - Unknown cases: an altered note, a note outside the scale, simultaneous notes, an unstored motif id, and a rhythm mismatch.
  - Building the lane leaves the song byte-identical.
  - The output is deterministic.
- `tests/gui/test_motif_lane_panel.cpp`: accessible names, filter, keyboard selection emits the time range, and the panel rebuilds after a document change.

**Constraints**: no schema change and no mutation.

## Constitution Check

- II: Qt-free and deterministic. Pass.
- VI: the lane makes no unsupported claims, and unknowns are labeled. Pass.
- V: tests are written first. Pass.

## Project Structure

```text
include/midigenesis/arrange/motif_lane.h, src/arrange/motif_lane.cpp (new)
src/gui/motif_lane_panel.{h,cpp} (new, not docked)
tests/core_standalone/motif_lane_check.cpp, tests/gui/test_motif_lane_panel.cpp, tests/arrangement.cmake
docs/round3/research/mg-440-motif-lane.md; S573 (Meredith, Lemström and Wiggins 2002, bibliographic record)
docs/round3/ux/capability-map.md
```
