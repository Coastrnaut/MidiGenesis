# Implementation Plan: MG-4163 The MIDI checks see overlaps across tracks, notes past the end and tempo changes inside a bar

**Branch**: `fix/midi-faults` (from fb5dd0b012) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Four report lines, no change to any song:

1. `validateComposition` (src/core/validate.cpp:76-133) gets a second pass after the per-track loop: per channel other than 9 (channel 10), the notes of every track that is not muted, sorted by start (then track order); per key a small table track -> last end. A note that starts before another track's last end gives `score.overlap_across_tracks` (Warning always, FR-002; skipped with `errorsOnly`, like every warning). Message: "same key K on channel C sounds in tracks 'A' and 'B' at once; the first note-off ends both". Located at the note (track id, note id, tick).
2. `formCheck` (src/analysis/findings.cpp:346-394): when no note starts at or after the requested end, the note that ends last (ties: lower track index, lower note id) is named when it ends after `barToTick(want + 1)`: form.extra_bars, same requested/actual fields, message "a note from bar X rings to bar Y, past the requested W bars and the one-bar ring-out". The start rule stays first and unchanged (FR-003).
3. `smfToComposition` (src/midi/smf.cpp:956-972): for a format 1 or 2 file, after the parts of one file track are made, when more than one part came from it: one `import.track_split_by_channel` line, "file track N 'name' plays on channels a, b; it became the parts 'x', 'y'" (track = the file track, tick 0).
4. Same function after the meters are set (smf.cpp:754-766): for each tempo change with tick > 0 whose bar position is not 0: one `import.tempo_inside_bar` line, "tempo change to B BPM at bar X beat Y (tick T) is inside a bar; it is kept at its tick" (track -1).
5. `isOpenNote` (src/midi/song_open.cpp:69-74) lists both new codes, so render, analyze, lanes export, the studio import and ws import show them as notes; `midigenesis validate` (src/cli/main.cpp:952-955) prints open notes as `note [code] message` instead of `warning [code] message`.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (validate, findings, SMF import, song open)
**Storage**: none
**Testing**: new `core.midi_checks_seen` (core program: the four planted cases and their clean twins in memory, both planted checks rejected); new `cli.midi_checks_seen` (CMake script: planted .mid files written by the core program, checked by `midigenesis validate`; a planted .mgproj and brief JSON checked by `midigenesis adherence --findings`); existing findings, import and validate tests unchanged
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: Qt-free core with CLI
**Constraints**: no song changes (FR-006); severity of overlaps never Error (FR-002); MGL grammar unchanged
**Scale/Scope**: about 90 lines of core code, one test program, one CMake script

## Constitution Check

- I toolchains: C++20, CMake. PASS
- II offline, deterministic: report lines in input order. PASS
- III Qt-free core: all code in mg_core (src/core, src/analysis, src/midi); CLI print in src/cli. PASS
- IV MIDI correctness: the reports name real MIDI effects (one note-off ends both notes). PASS
- V proportionate verification: core cases with planted checks, command-line cases. PASS
- VI honest claims: notes say "kept"; nothing claims a change. PASS
- VII provenance: hand-made fixtures. PASS

Post-design: PASS.

## Project Structure

### Documentation

```text
specs/4163-mg-4163-midi-checks-across-tracks-and-end/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/report-lines.md
├── checks/committed-plans.md   (after the combined build)
└── tasks.md
```

### Source Code

```text
src/core/validate.cpp                         EDIT cross-track pass
src/analysis/findings.cpp                     EDIT ring-out rule in formCheck
src/midi/smf.cpp                              EDIT split line, tempo line
include/midigenesis/midi/song_open.h          EDIT two code constants
src/midi/song_open.cpp                        EDIT isOpenNote lists them
src/cli/main.cpp                              EDIT validate prints open notes as notes
tests/core_standalone/midi_checks_seen_check.cpp   NEW core cases; `write DIR` writes the planted files
tests/cli/midi_checks_seen.cmake              NEW command-line cases
tests/core/CMakeLists.txt                     EDIT register both
docs/cli/README.md                            EDIT the two import notes and the overlap warning in the lists of codes
```

Code read for this plan: validate.cpp:76-133 (per-track `LastEnds`, line 99); findings.cpp:346-394 (start rule 380-393); smf.cpp:707-726 (tempos kept at tick), 754-766 (meters), 956-972 (parts per channel, names "name chN"); song_open.cpp:69-74; main.cpp:936-960; adherence_cli.cpp:1-30 (`adherence FILE --brief BRIEF.json --findings`).

**Structure Decision**: each report at the place that already makes its neighbours.

## Complexity Tracking

None.
