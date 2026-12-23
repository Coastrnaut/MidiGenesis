# Implementation Plan: The song's plan comes back from its MIDI file (MG-3923)

**Branch**: `feat/r7-g093-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Split of**: MG-2119 part d ([plan §d](../2119-mg-2119-exported-midi-or-package-system-persist-part-2-of-2/plan.md))

## Summary

Research found that MG-2723 (merged) already has the marks and the reader that MG-2119's plan §d describes: `midi::addPlanMarks`
writes `mg:section` and `mg:motif` (and `mg:motif_note`) marks, and `midi::readPlanMarks` runs on every import beside
readChordMarks, warning `import.plan_mark_ignored`. They are written only by `mg export` / `mg midi-export --plan-marks`. The gap is
the studio: `studio export --song-marks` writes chords and roles only, so a studio MIDI loses the plan. So this part does not add a
second set of marks to song_marks.cpp (the 2119 plan's file list); it turns on the existing plan marks with `--song-marks` in
`studio export --format mid` and `--format package` (BundleOptions::planMarks), updates the option's description and regenerates
the command catalogue. Without `--song-marks` the bytes are unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_core (midi::addPlanMarks, readPlanMarks), mg_studio_cli
**Testing**: mg_core_tests program `plan_marks_roundtrip_check` (in process, as atomic_export_check), registered as
`backlog.cap_0502.ac05_plan_fields_round_trip_midi`
**Constraints**: offline; default bytes unchanged; Qt-free
**Scale/Scope**: about 5 lines in src/cli/studio/studio_album_export.cpp, the option text, the catalogue, one test

## Constitution Check

- Qt-free core: no core change. Pass.
- Byte identity: without `--song-marks` nothing changes; with it, the file gains plan marks (the option's stated purpose). Pass.
- Planted fault `energy-dropped`. Pass. No provider, no spend. Pass.

## Design

- studio_album_export.cpp, `--format mid`: `if (songMarks) { midi::addSongMarks(score, file); midi::addPlanMarks(score, file); }`.
- `--format package`: `opt.planMarks = songMarks;` beside `opt.songMarks` (only full_composition.mid gets them, MG-2723).
- The `song_marks` option description: "write the chords, the role of each part, the sections (energy, tension) and the motifs".
- Regenerate the catalogues (cmake/regen_generated.cmake) for the description.

## Test

tests/cli/studio/export/plan_marks_roundtrip_check.cpp (the test name of the 2119 plan; the folder is the studio export tests',
since it drives `studio export`): a project from an MGL song is given four sections with distinct energy and tension, two motifs
and chords; then
1. `studio export --format mid --song-marks`, read back with readSmf + smfToComposition: chords, sections (label, type, start, bars,
   energy, tension), motifs and roles equal the source;
2. `studio export --format mid` without marks: the bytes equal `writeSmf(compositionToSmf(score, V3))` of the same version;
3. the file of 1 with one mg:section mark's JSON broken: 1 `import.plan_mark_ignored` warning, the other sections kept;
4. planted `energy-dropped`: the read-back with each section's energy reset to 0.5 fails the comparison.

## Project Structure

```text
src/cli/studio/studio_album_export.cpp                  # mid + package: plan marks with --song-marks; option text
tests/cli/studio/export/plan_marks_roundtrip_check.cpp  # new
tests/core/CMakeLists.txt, core-step-dropped-tests.tsv  # registration
tests/resources/generated/...                           # regenerated catalogue
```
