# Implementation Plan: Chord-only song not empty; declared vs estimated key (MG-3782)

**Branch**: `feat/g-studio-window-3` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Two Qt-free shell helpers: `songHasContent(song)` (a note in any track, or a chord) replaces the notes-only test of the
studio's empty-song state of the panel headers (the Simple page's MG-1684 rule keeps counting notes: its Listen and Export MIDI need notes and it never labels the song empty); `keyRows(song)` gives one row for the whole song and one
per section with the declared key at the span start, the notes-only key estimate of the span's pitched notes (undefined
when none sounds or the estimate is flat) and a strict mismatch flag. The Inspector dock shows the rows as text lines in
a new read-only label `inspectorKeyCheck`, refreshed with the panel.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets (Inspector, panel headers); mg_core (helpers) | **Testing**:
`mg_studio_tests test_song_content_key chordOnlySongNotEmpty` -> `backlog.cap_0247.ac06_chord_only_song_not_empty`;
`... declaredVsEstimatedKey` -> `backlog.cap_0247.ac07_declared_vs_estimated_key`; core checks in
`tests/core_standalone/shell_simple_check.cpp`
**Constraints**: helpers in src/shell (mg_core, no Qt); the estimate is `analysis::estimateKeyWith` with
`KeyMode::NotesOnly` and default options (no new estimator); deterministic, offline

## Constitution Check

- Qt-free core: helpers use Composition and analysis only. PASS
- No fabricated judgement: the row shows measured facts (declared, estimated, equal or not), never "wrong key". PASS
- Read-only: no song change; the label is not an editing control. PASS

## Project Structure

```text
include/midigenesis/shell/song_content.h      # songHasContent, KeyRow, keyRows, keyRowText
src/shell/song_content.cpp
src/gui/panel_help.cpp                        # empty-song rule
src/gui/context_inspector.h/.cpp              # inspectorKeyCheck label
tests/core_standalone/shell_simple_check.cpp  # helper checks
tests/gui/test_song_content_key.cpp           # two offscreen slots
tests/qt/CMakeLists.txt                       # two registrations
```

See [research.md](research.md), [data-model.md](data-model.md), [contracts/key-rows.md](contracts/key-rows.md),
[quickstart.md](quickstart.md). Post-design constitution check: PASS.
