# Implementation Plan: MG-2287 melody conflict set and tied repeat pattern

**Branch**: `feat/r7-g058-evaluation` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Extend MG-036's `constrainedMelody`: an exact conflict explainer (`explainMelodyConflict`) with a deletion-based minimal
conflict set, a repeat pattern with ties in `SearchConstraints`, and refusal text naming the set. Defaults keep outputs.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core generators (melody.cpp helpers scalePitchesInRange,
isChordTone, Context) · **Storage**: N/A · **Testing**: `mg_core_tests mg2287_melody_conflict_check acNN` →
backlog.r8_014.ac01..ac03 · **Target Platform**: Windows, Linux, macOS · **Project Type**: library · **Performance Goals**:
exact check within 200,000 nodes · **Constraints**: Qt-free; no change to generated notes under defaults; the rng draw
sequence is unchanged when no pattern is set · **Scale/Scope**: phrases of up to tens of positions

## Constitution Check

Qt-free PASS; determinism PASS (no new draws; candidates skipped only when a pattern is set); new songs only PASS;
offline PASS.

## Design decisions

- D1 Shared cell builder: positions, step, strong flag and chord per position computed as in constrainedMelody.
- D2 Exact check: depth-first over positions with candidate lists filtered by active constraints, pruned by max leap
  against the previous pitch and repeat equality; node budget 200,000 → `undecided`.
- D3 Conflict set: deletion order range, max_leap, end_pitch, chord_tones_strong_beats, repeat_pattern (only constraints
  that are active: repeat_pattern only when set, chord tones only when on).
- D4 Pattern in the beam: a position with repeatOf[k] >= 0 accepts only st.seq[repeatOf[k]]; the rng draw for a skipped
  candidate is not taken (only when the pattern is set). Validation `search.bad_spec` for bad entries.
- D5 Ties: after the beam, notes whose position repeats the one before (tieRepeats) are merged into the previous note.
- D6 Refusal: on beam failure call the explainer; message gains "; minimal conflict: a, b" or "; a line exists, widen the
  beam (beamWidth N)" or "; undecided within the search budget".

## Project Structure

```text
include/midigenesis/generators/generators.h   (SearchConstraints fields; MelodyConflictReport; explainMelodyConflict)
src/generators/melody.cpp                     (explainer, pattern, ties, refusal)
tests/core_standalone/mg2287_melody_conflict_check.cpp (new)
tests/core/CMakeLists.txt                     (3 registrations)
```

## Complexity Tracking

None.
